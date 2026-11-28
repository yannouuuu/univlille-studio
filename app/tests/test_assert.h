#ifndef ULILLE_TEST_ASSERT_H
#define ULILLE_TEST_ASSERT_H

#include <stdio.h>
#include <stdlib.h>

#define UL_CHECK(cond)                                                     \
  do {                                                                     \
    if (!(cond)) {                                                         \
      fprintf(stderr, "CHECK FAILED (%s:%d): %s\n", __FILE__, __LINE__,    \
              #cond);                                                      \
      abort();                                                             \
    }                                                                      \
  } while (0)

#endif
