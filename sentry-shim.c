// a no-op shim for sentry, used for crash diagnostics / analytics.
// it's not like this is an intended way to use the bridge anyways.
#include <stddef.h>

typedef struct sentry_options_s sentry_options_t;
typedef struct sentry_value_s *sentry_value_t;

typedef struct
{
  unsigned char bytes[16];
} sentry_uuid_t;

struct sentry_options_s
{
  int dummy;
};

static struct sentry_options_s options;

sentry_options_t *sentry_options_new(void)
{
  return &options;
}

void sentry_options_set_dsn(
    sentry_options_t * /*opts*/,
    const char * /*dsn*/)
{ }

void sentry_options_set_release(
    sentry_options_t * /*opts*/,
    const char * /*release*/)
{ }

void sentry_options_set_debug(
    sentry_options_t * /*opts*/,
    int /*debug*/)
{ }

void sentry_options_set_symbolize_stacktraces(
    sentry_options_t * /*opts*/,
    int /*val*/)
{ }

void sentry_options_set_database_path(
    sentry_options_t * /*opts*/,
    const char * /*path*/)
{ }

int sentry_init(sentry_options_t * /*options*/)
{
  return 0;
}

int sentry_close(void)
{
  return 0;
}

int sentry_uuid_is_nil(const sentry_uuid_t * /*uuid*/)
{
  return 1;
}

sentry_uuid_t sentry_capture_event(sentry_value_t /*event*/)
{
  return (sentry_uuid_t){ { 0 } };
}

sentry_value_t sentry_value_new_message_event(
    int /*level*/,
    const char * /*logger*/,
    const char * /*text*/)
{
  return NULL;
}
