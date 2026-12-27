#include <stdio.h>
#include "map.h"

int main() {
	map_float_t m;
    map_init(&m);
	map_set(&m, "testkey", 123.567);
	map_set(&m, "key", 163.567);
	float *val = map_get(&m, "testkey");
    float *val2 = map_get(&m, "key");
    if (val) {
        printf("value: %d\n", *val);
    }
	if (val2) {
        printf("value: %d\n", *val);
    }
	else {
        printf("value not found\n");
    }
	map_deinit(&m);
    return 0;
}

