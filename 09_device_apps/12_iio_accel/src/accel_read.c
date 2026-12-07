#include <math.h>
#include <stdio.h>

static int read_number(const char *device, const char *attribute, double *value)
{
    char path[512];
    int length = snprintf(path, sizeof path, "%s/%s", device, attribute);
    if (length < 0 || (size_t)length >= sizeof path) {
        fprintf(stderr, "Path too long for %s\n", attribute);
        return -1;
    }

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return -1;
    }

    int fields = fscanf(file, "%lf", value);
    if (fields != 1) {
        if (ferror(file))
            perror(path);
        else
            fprintf(stderr, "%s: expected a number\n", path);
        fclose(file);
        return -1;
    }

    if (fclose(file) == EOF) {
        perror(path);
        return -1;
    }
    if (!isfinite(*value)) {
        fprintf(stderr, "%s: expected a finite number\n", path);
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <IIO device directory>\n", argv[0]);
        return 2;
    }

    const char *attributes[] = {
        "in_accel_x_raw", "in_accel_y_raw", "in_accel_z_raw"
    };
    double scale;
    double raw[3];
    double accel[3];

    if (read_number(argv[1], "in_accel_scale", &scale) < 0)
        return 1;

    for (size_t i = 0; i < sizeof raw / sizeof raw[0]; ++i) {
        if (read_number(argv[1], attributes[i], &raw[i]) < 0)
            return 1;
        accel[i] = raw[i] * scale;
    }

    printf("scale=%.9g m/s^2 per count\n", scale);
    for (size_t i = 0; i < sizeof raw / sizeof raw[0]; ++i)
        printf("%c: raw=%.0f, acceleration=%+.3f m/s^2\n",
               "XYZ"[i], raw[i], accel[i]);

    double magnitude = sqrt(accel[0] * accel[0] + accel[1] * accel[1] +
                            accel[2] * accel[2]);
    printf("magnitude=%.3f m/s^2\n", magnitude);
    return 0;
}
