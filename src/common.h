#pragma once
#define VALUES_SIZE 5
#define NAMES_SIZE 16 * 6
enum Header {
    NAMES = 1,
    DEFAULT, 
    VALUES,
    ACK
};