#ifndef QOTIK_CORE_VERSION_H
#define QOTIK_CORE_VERSION_H

#define QOTIK_VERSION_MAJOR                      0
#define QOTIK_VERSION_MINOR                      1
#define QOTIK_VERSION_PATCH                      0
#define QOTIK_VERSION_CHECK(major, minor, patch) (((major) << 16) | ((minor) << 8) | (patch))
#define QOTIK_VERSION        QOTIK_VERSION_CHECK(QOTIK_VERSION_MAJOR, QOTIK_VERSION_MINOR, QOTIK_VERSION_PATCH)
#define QOTIK_VERSION_STRING "0.1.0"

#endif // QOTIK_CORE_VERSION_H
