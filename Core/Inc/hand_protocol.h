/*
 * hand_protocol.h
 *
 *  Created on: Mar 5, 2026
 *      Author: Admin
 */

#ifndef INC_HAND_PROTOCOL_H_
#define INC_HAND_PROTOCOL_H_


#include <stdint.h>

/* Defines */
#define HAND_FRAME_LEN          20      /* Safe padded length for SPI transmit/receive */
#define HAND_HEADER1            0xEB
#define HAND_HEADER2            0xEA
#define HAND_DEFAULT_ID         0x0A    /* Default hand ID, can be changed */
#define HAND_DATA_LEN           0x0C    /* Length field: type (1) + data (10) + checksum (1) */
#define HAND_NUM_FINGERS        5       /* Thumb, Palm, Index, Middle, Ring */

/* Instruction Types (Commands) */
#define INST_SET_POSITION       0x01
#define INST_SET_VEL_LIMIT      0x02
#define INST_SET_TORQUE_LIMIT   0x03
#define INST_SET_CURRENT_LIMIT  0x04
#define INST_GET_STATUS         0x05

/* Response Types */
#define RESP_POSITION           0x11
#define RESP_VEL_LIMIT          0x12
#define RESP_TORQUE_LIMIT       0x13
#define RESP_CURRENT_LIMIT      0x14
#define RESP_STATUS             0x15

/* Finger Indices */
#define FINGER_THUMB            0
#define FINGER_PALM             1
#define FINGER_INDEX            2
#define FINGER_MIDDLE           3
#define FINGER_RING             4

#define HAND_RESP_HEADER1 0xBE
#define HAND_RESP_HEADER2 0xBA

/* Structure for Hand Configuration */
typedef struct {
    uint8_t hand_id;                    /* Hand ID */
    uint8_t tx_buffer[HAND_FRAME_LEN];  /* Transmit buffer */
    uint8_t rx_buffer[HAND_FRAME_LEN];  /* Receive buffer */
    /* Add SPI handle or other STM32 specifics if needed */
} HandProtocol_t;

/* Function Prototypes */

/**
 * @brief Initialize the hand protocol structure.
 * @param hand Pointer to HandProtocol_t structure.
 * @param id Hand ID (default HAND_DEFAULT_ID).
 */
void HandProtocol_Init(HandProtocol_t *hand, uint8_t id);

/**
 * @brief Calculate checksum (2's complement negation).
 * @param buf Buffer to checksum.
 * @param len Length to checksum (up to but not including checksum byte).
 * @return Checksum value.
 */
uint8_t HandProtocol_CalculateChecksum(const uint8_t *buf, uint8_t len);

/**
 * @brief Build a command frame.
 * @param hand Pointer to HandProtocol_t.
 * @param inst_type Instruction type (e.g., INST_SET_POSITION).
 * @param values Array of 5 uint16_t values (or NULL for no data, like status).
 */
void HandProtocol_BuildFrame(HandProtocol_t *hand, uint8_t inst_type, const uint16_t *values);

/**
 * @brief Set joint positions.
 * @param hand Pointer to HandProtocol_t.
 * @param positions Array of 5 uint16_t (0-1000 scaled).
 */
void HandProtocol_SetPosition(HandProtocol_t *hand, const uint16_t positions[HAND_NUM_FINGERS]);

/**
 * @brief Set velocity limits.
 * @param hand Pointer to HandProtocol_t.
 * @param velocities Array of 5 uint16_t (0-1000 scaled).
 */
void HandProtocol_SetVelocityLimit(HandProtocol_t *hand, const uint16_t velocities[HAND_NUM_FINGERS]);

/**
 * @brief Set torque limits.
 * @param hand Pointer to HandProtocol_t.
 * @param torques Array of 5 uint16_t (0-1000 scaled).
 */
void HandProtocol_SetTorqueLimit(HandProtocol_t *hand, const uint16_t torques[HAND_NUM_FINGERS]);

/**
 * @brief Set current limits.
 * @param hand Pointer to HandProtocol_t.
 * @param currents Array of 5 uint16_t (0-1000 scaled).
 */
void HandProtocol_SetCurrentLimit(HandProtocol_t *hand, const uint16_t currents[HAND_NUM_FINGERS]);

/**
 * @brief Get hand status (builds command frame with no data).
 * @param hand Pointer to HandProtocol_t.
 */
void HandProtocol_GetStatus(HandProtocol_t *hand);

/* Optional: Parse response functions if needed */
/**
 * @brief Parse a parameter response (e.g., position, velocity).
 * @param rx_buf Receive buffer.
 * @param values Output array of 5 uint16_t.
 * @return 1 if valid response, 0 otherwise.
 */
uint8_t HandProtocol_ParseParamResponse(const uint8_t *rx_buf, uint16_t values[HAND_NUM_FINGERS]);

/**
 * @brief Parse status response.
 * @param rx_buf Receive buffer.
 * @param voltage Output voltage (scaled).
 * @param current Output current (scaled).
 * @param temp Output overall temp.
 * @param error Output overall error.
 * @param finger_temps Output array of 5 uint8_t temps.
 * @param finger_errors Output array of 5 uint8_t errors.
 * @return 1 if valid, 0 otherwise.
 */
uint8_t HandProtocol_ParseStatusResponse(const uint8_t *rx_buf, uint8_t *voltage, int8_t *current, uint8_t *temp, uint8_t *error,
                                         uint8_t finger_temps[HAND_NUM_FINGERS], uint8_t finger_errors[HAND_NUM_FINGERS]);


#endif /* INC_HAND_PROTOCOL_H_ */
