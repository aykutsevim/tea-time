/* Host test entry point: registers every group and runs all cases. */
#define TEST_RUNNER_IMPLEMENTATION
#include "test_runner.h"

void state_register(void);
void countdown_register(void);
void format_register(void);
void validation_register(void);
void alert_register(void);
void quiet_register(void);
void resume_register(void);

int main(void)
{
    state_register();
    countdown_register();
    format_register();
    validation_register();
    alert_register();
    quiet_register();
    resume_register();
    return test_run_all() ? 1 : 0;
}
