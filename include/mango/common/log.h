#ifndef MANGO_LOG_H
#define MANGO_LOG_H

#include <stdbool.h>
#include <wlr/util/log.h>

 


void mango_log_init(enum wlr_log_importance verbosity, wlr_log_func_t callback);

 











void mango_error_impl(bool log, enum wlr_log_importance verbosity,
					  const char *file, int line, const char *fmt, ...)
	__attribute__((format(printf, 5, 6)));

void mango_error_untagged(enum wlr_log_importance verbosity, const char *fmt,
						  ...) __attribute__((format(printf, 2, 3)));

 

#define mango_error(log, verbosity, fmt, ...)                                  \
	mango_error_impl((log), (verbosity), __FILE__, __LINE__,                   \
					 (fmt), ##__VA_ARGS__)

#endif
