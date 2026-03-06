/* hand_protocol.c */

#include "hand_protocol.h"
#include <string.h> /* For memset */

/* Initialize */
void HandProtocol_Init(HandProtocol_t *hand, uint8_t id) {
    hand->hand_id = (id == 0) ? HAND_DEFAULT_ID : id;
    memset(hand->tx_buffer, 0, HAND_FRAME_LEN);
    memset(hand->rx_buffer, 0, HAND_FRAME_LEN);
}

/* Checksum */
uint8_t HandProtocol_CalculateChecksum(const uint8_t *buf, uint8_t len) {
    uint8_t sum = 0;
    for (uint8_t i = 0; i < len; i++) {
        sum += buf[i];
    }
    return (~sum) + 1; /* 2's complement negation */
}

/* Build Frame */
void HandProtocol_BuildFrame(HandProtocol_t *hand, uint8_t inst_type, const uint16_t *values) {
    memset(hand->tx_buffer, 0, HAND_FRAME_LEN);

    hand->tx_buffer[0] = HAND_HEADER1;
    hand->tx_buffer[1] = HAND_HEADER2;
    hand->tx_buffer[2] = hand->hand_id;
    hand->tx_buffer[3] = HAND_DATA_LEN;
    hand->tx_buffer[4] = inst_type;

    if (values != NULL) {
        for (int i = 0; i < HAND_NUM_FINGERS; i++) {
            uint16_t val = values[i];
            hand->tx_buffer[5 + i * 2] = (val >> 8) & 0xFF; /* MSB */
            hand->tx_buffer[5 + i * 2 + 1] = val & 0xFF;     /* LSB */
        }
    } /* Else zeros for get status */

    /* Checksum at position 15 (0-14 summed) */
    hand->tx_buffer[15] = HandProtocol_CalculateChecksum(hand->tx_buffer, 15);
}

/* Set Position */
void HandProtocol_SetPosition(HandProtocol_t *hand, const uint16_t positions[HAND_NUM_FINGERS]) {
    HandProtocol_BuildFrame(hand, INST_SET_POSITION, positions);
}

/* Set Velocity Limit */
void HandProtocol_SetVelocityLimit(HandProtocol_t *hand, const uint16_t velocities[HAND_NUM_FINGERS]) {
    HandProtocol_BuildFrame(hand, INST_SET_VEL_LIMIT, velocities);
}

/* Set Torque Limit */
void HandProtocol_SetTorqueLimit(HandProtocol_t *hand, const uint16_t torques[HAND_NUM_FINGERS]) {
    HandProtocol_BuildFrame(hand, INST_SET_TORQUE_LIMIT, torques);
}

/* Set Current Limit */
void HandProtocol_SetCurrentLimit(HandProtocol_t *hand, const uint16_t currents[HAND_NUM_FINGERS]) {
    HandProtocol_BuildFrame(hand, INST_SET_CURRENT_LIMIT, currents);
}

/* Get Status */
void HandProtocol_GetStatus(HandProtocol_t *hand) {
    HandProtocol_BuildFrame(hand, INST_GET_STATUS, NULL);
}

/* Parse Param Response (e.g., position, velocity) */
uint8_t HandProtocol_ParseParamResponse(const uint8_t *rx_buf, uint16_t values[HAND_NUM_FINGERS]) {
    if (rx_buf[0] != HAND_RESP_HEADER1 || rx_buf[1] != HAND_RESP_HEADER2 || rx_buf[3] != HAND_DATA_LEN) {
        return 0; /* Invalid frame */
    }

    uint8_t resp_type = rx_buf[4];
    if (resp_type < RESP_POSITION || resp_type > RESP_CURRENT_LIMIT) {
        return 0; /* Not a param response */
    }

    /* Verify checksum */
    uint8_t calc_checksum = HandProtocol_CalculateChecksum(rx_buf, 15);
    if (rx_buf[15] != calc_checksum) {
        return 0;
    }

    /* Extract values */
    for (int i = 0; i < HAND_NUM_FINGERS; i++) {
        values[i] = (rx_buf[5 + i * 2] << 8) | rx_buf[5 + i * 2 + 1];
    }
    return 1;
}

/* Parse Status Response */
uint8_t HandProtocol_ParseStatusResponse(const uint8_t *rx_buf, uint8_t *voltage, int8_t *current, uint8_t *temp, uint8_t *error,
                                         uint8_t finger_temps[HAND_NUM_FINGERS], uint8_t finger_errors[HAND_NUM_FINGERS]) {
    if (rx_buf[0] != HAND_RESP_HEADER1 || rx_buf[1] != HAND_RESP_HEADER2 || rx_buf[4] != RESP_STATUS) {
        return 0; /* Invalid */
    }

    /* Assuming length 0x0C but data up to 19; check checksum at 19? Adjust based on actual */
    /* For simplicity, assume checksum at end of data (byte 19) */
    uint8_t calc_checksum = HandProtocol_CalculateChecksum(rx_buf, 19);
    if (rx_buf[19] != calc_checksum) {
        return 0;
    }

    *voltage = rx_buf[5];
    *current = (int8_t)rx_buf[6]; /* Signed? Based on table -0.256 to 0.256 */
    *temp = rx_buf[7];
    *error = rx_buf[8];

    for (int i = 0; i < HAND_NUM_FINGERS; i++) {
        finger_temps[i] = rx_buf[9 + i * 2];
        finger_errors[i] = rx_buf[9 + i * 2 + 1];
    }
    return 1;
}
