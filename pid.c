#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>

#define EPSILON 0.5f

#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))

typedef struct {
    float setpoint, error, integral;
    float k_p, k_d, k_i;
    float dt;
} pid_desc;

void pid_desc_print(pid_desc* desc) {
    printf("{\n");
    printf("    k_p = %.3f\n", desc->k_p);
    printf("    k_d = %.3f\n", desc->k_d);
    printf("    k_i = %.3f\n", desc->k_i);
    printf("}");
    printf("\n");
}

typedef struct {
    float x, x_prev, a;
} PhysicsObject;

void physics_object_print(PhysicsObject* obj) {
    printf("{\n");
    printf("    PhyisicsObject.x      = %.3f\n", obj->x);
    printf("    PhyisicsObject.x_prev = %.3f\n", obj->x_prev);
    printf("    PhyisicsObject.a      = %.3f\n", obj->a);
    printf("}");
    printf("\n");
}

float pid(pid_desc* desc, float x) {
    float setpoint = desc->setpoint;
    float integral = desc->integral;
    float k_p, k_d, k_i;
    k_p = desc->k_p;
    k_d = desc->k_d;
    k_i = desc->k_i;

    float error = setpoint - x;

    integral += error * desc->dt;
    desc->integral = integral;

    float derivative = (error - desc->error) / desc->dt;

    desc->error = error;

    float output = k_p * error + k_d * derivative + k_i * integral;
    return output;
}

void verlet_integration(PhysicsObject* obj, float dt) {
    obj->x = 2 * obj->x - obj->x_prev + obj->a * powf(dt, 2);
}

void set_conio_terminal_mode() {
    struct termios new_termios;
    tcgetattr(0, &new_termios);
    new_termios.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(0, TCSANOW, &new_termios);
    fcntl(0, F_SETFL, O_NONBLOCK);
}

int kbhit() {
    int ch = getchar();
    if (ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
}

int main() {
    set_conio_terminal_mode();

    float time = 0.0f;
    float dt = 0.01f;
    PhysicsObject obj = {
        .x = 0.0f,
        .x_prev = 0.0f,
        .a = 0.0f,
    };

    pid_desc pid_config = {
        .setpoint = 10.0f,
        .error = 0.0f,
        .integral = 0.0f,
        .k_p = 0.50f,
        .k_d = 0.05f,
        .k_i = 0.01f,
        .dt = dt,
    };

    while (1) {
        float pid_output = pid(&pid_config, obj.x);
        obj.a = pid_output;
        float x_prev = obj.x;
        verlet_integration(&obj, dt);
        obj.x_prev = x_prev;
        time += dt;

        float distance = fabs(obj.x - pid_config.setpoint);
        printf("\033[H\033[2J");
        printf("time     = %.3f s\n", time);
        printf("distance = %.3f", distance);
        if (distance > EPSILON) {
            printf(" !!!");
        }
        printf("\n");
        printf("[");
        for (int i = 0; i < MIN(distance, 50); i++) {
            printf("#");
        }
        for (int i = MIN(distance, 50); i < 50; i++) {
            printf(" ");
        }
        printf("]");
        printf("\n");
        printf("setpoint = %.3f\n", pid_config.setpoint);
        physics_object_print(&obj);
        pid_desc_print(&pid_config);

        printf("\n");
        printf("[q/a] +/- 0.100 k_p\n");
        printf("[w/s] +/- 0.010 k_d\n");
        printf("[e/d] +/- 0.001 k_i\n");
        printf("[p] change setpoint\n");

        if (kbhit()) {
            char c = getchar();
            switch (c) {
                case 'q':
                    pid_config.k_p += 0.1f;
                    break;
                case 'a':
                    pid_config.k_p -= 0.1f;
                    break;
                case 'w':
                    pid_config.k_d += 0.01f;
                    break;
                case 's':
                    pid_config.k_d -= 0.01f;
                    break;
                case 'e':
                    pid_config.k_i += 0.001f;
                    break;
                case 'd':
                    pid_config.k_i -= 0.001f;
                    break;
                case 'p':
                    pid_config.setpoint += 10;
                    break;
                case 'x':
                    return 0;  // uscita
            }
        }

        usleep(1000 * 1000 * dt);
    }
}
