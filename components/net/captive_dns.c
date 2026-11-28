/*
 * Minimal UDP/53 captive-portal DNS responder (Core 0, no LVGL).
 * Answers A/ANY queries with the SoftAP IPv4 address (192.168.4.1, TTL 60) and replies
 * empty NOERROR to AAAA/HTTPS queries so modern iOS/Android sheets open promptly (research.md R4).
 */
#include "captive_dns.h"

#include <errno.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"

static const char *TAG = "captive_dns";

#define DNS_PORT         53
#define DNS_MAX_PACKET   512
#define DNS_HDR_LEN      12
#define DNS_TYPE_A       1u
#define DNS_TYPE_ANY     255u
#define DNS_CLASS_IN     1u
#define DNS_TTL_SECONDS  60u
#define DNS_TASK_STACK   3072
#define DNS_TASK_PRIO    4
#define DNS_TASK_CORE    0

static atomic_bool s_running;
static TaskHandle_t s_task;
static uint32_t s_ip_be;
static uint8_t s_dns_req[DNS_MAX_PACKET];
static uint8_t s_dns_resp[DNS_MAX_PACKET];

static size_t build_dns_reply(const uint8_t *req, size_t req_len, uint8_t *resp, size_t resp_cap,
                              uint32_t ip_be)
{
    if (req_len < DNS_HDR_LEN || resp_cap < DNS_MAX_PACKET) {
        return 0;
    }

    /* Ignore responses (QR=1) or queries with 0 questions. */
    if ((req[2] & 0x80u) != 0u) {
        return 0;
    }
    uint16_t qdcount = (uint16_t)(((uint16_t)req[4] << 8) | req[5]);
    if (qdcount == 0u) {
        return 0;
    }

    /* Walk first QNAME safely. */
    size_t pos = DNS_HDR_LEN;
    while (pos < req_len) {
        uint8_t lab_len = req[pos];
        if (lab_len == 0u) {
            pos++;
            break;
        }
        /* Reject compression pointers or truncated labels in question. */
        if ((lab_len & 0xC0u) != 0u || pos + 1u + lab_len >= req_len) {
            return 0;
        }
        pos += 1u + lab_len;
    }

    if (pos + 4u > req_len) {
        return 0;
    }

    uint16_t qtype = (uint16_t)(((uint16_t)req[pos] << 8) | req[pos + 1u]);
    uint16_t qclass = (uint16_t)(((uint16_t)req[pos + 2u] << 8) | req[pos + 3u]);
    size_t qend = pos + 4u;

    if (qend > resp_cap) {
        return 0;
    }
    memcpy(resp, req, qend);

    /* Header: QR=1, AA=1, copy RD, RA=0, RCODE=0 (NOERROR), QDCOUNT=1. */
    resp[2] = (uint8_t)(0x84u | (req[2] & 0x01u));
    resp[3] = 0x00u;
    resp[4] = 0x00u;
    resp[5] = 0x01u;
    resp[6] = 0x00u;
    resp[7] = 0x00u;
    resp[8] = 0x00u;
    resp[9] = 0x00u;
    resp[10] = 0x00u;
    resp[11] = 0x00u;

    if ((qtype == DNS_TYPE_A || qtype == DNS_TYPE_ANY) && qclass == DNS_CLASS_IN &&
        qend + 16u <= resp_cap) {
        resp[7] = 0x01u; /* ANCOUNT = 1 */
        uint8_t *ans = resp + qend;
        ans[0] = 0xC0u; /* Name pointer to offset 12 */
        ans[1] = 0x0Cu;
        ans[2] = 0x00u; /* TYPE = A */
        ans[3] = 0x01u;
        ans[4] = 0x00u; /* CLASS = IN */
        ans[5] = 0x01u;
        ans[6] = 0x00u; /* TTL */
        ans[7] = 0x00u;
        ans[8] = 0x00u;
        ans[9] = (uint8_t)DNS_TTL_SECONDS;
        ans[10] = 0x00u; /* RDLENGTH = 4 */
        ans[11] = 0x04u;
        memcpy(ans + 12u, &ip_be, 4u);
        return qend + 16u;
    }

    /* Empty NOERROR for AAAA / HTTPS / SVCB / other query types. */
    return qend;
}

static void dns_task(void *arg)
{
    (void)arg;
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        ESP_LOGE(TAG, "socket failed: errno=%d", errno);
        atomic_store(&s_running, false);
        s_task = NULL;
        vTaskDelete(NULL);
        return;
    }

    int reuse = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct timeval tv = {
        .tv_sec = 0,
        .tv_usec = 250000,
    };
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(DNS_PORT),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        ESP_LOGE(TAG, "bind(:53) failed: errno=%d", errno);
        close(sock);
        atomic_store(&s_running, false);
        s_task = NULL;
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "started UDP/53 captive responder");

    while (atomic_load(&s_running)) {
        struct sockaddr_in src;
        socklen_t slen = sizeof(src);
        ssize_t n = recvfrom(sock, s_dns_req, sizeof(s_dns_req), 0, (struct sockaddr *)&src, &slen);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                continue;
            }
            ESP_LOGW(TAG, "recvfrom error: errno=%d", errno);
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        size_t rlen = build_dns_reply(s_dns_req, (size_t)n, s_dns_resp, sizeof(s_dns_resp), s_ip_be);
        if (rlen > 0u) {
            (void)sendto(sock, s_dns_resp, rlen, 0, (struct sockaddr *)&src, slen);
        }
    }

    close(sock);
    ESP_LOGI(TAG, "stopped UDP/53 captive responder");
    s_task = NULL;
    vTaskDelete(NULL);
}

esp_err_t captive_dns_start(uint32_t ipv4_be)
{
    if (atomic_load(&s_running)) {
        return ESP_OK;
    }
    s_ip_be = ipv4_be;
    atomic_store(&s_running, true);
    BaseType_t ok = xTaskCreatePinnedToCore(dns_task, "captive_dns", DNS_TASK_STACK, NULL,
                                            DNS_TASK_PRIO, &s_task, DNS_TASK_CORE);
    if (ok != pdPASS) {
        atomic_store(&s_running, false);
        s_task = NULL;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void captive_dns_stop(void)
{
    if (!atomic_load(&s_running) && s_task == NULL) {
        return;
    }
    atomic_store(&s_running, false);
    for (int i = 0; i < 40 && s_task != NULL; i++) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
