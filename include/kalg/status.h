/* SPDX-License-Identifier: MIT */
#ifndef KALG_STATUS_H
#define KALG_STATUS_H

typedef enum kalg_status {
    KALG_OK = 0,
    KALG_ERR_INVALID = -1,
    KALG_ERR_NOMEM = -2,
    KALG_ERR_FULL = -3,
    KALG_ERR_DUPLICATE = -4,
    KALG_ERR_NOT_FOUND = -5,
    KALG_ERR_OVERFLOW = -6
} kalg_status_t;

#endif /* KALG_STATUS_H */
