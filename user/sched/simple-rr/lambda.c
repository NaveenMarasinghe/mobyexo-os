#include <scheduler.h>
#include <lambda.h>


lid_t lambda_create(func_t f) {
    return scheduler_add_lambda(f);
}
