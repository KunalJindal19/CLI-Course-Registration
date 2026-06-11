#include "AllHeaders.h"

struct student {
    int id;
    char name[255];
    char password[255];
    int active;
};

struct admin {
    int id;
    char name[255];
    char password[255];
};

struct faculty {
    int id;
    char name[255];
    char password[255];
};

struct course {
    int id;
    char name[255];
    int hours;
};

struct enrollment {
    int student_id;
    int course_id;
    struct tm date_and_time;
};

struct teaches {
    int faculty_id;
    int course_id;
    struct tm date_and_time;
};


int main(){
//    printf("%d\n",chdir("./course_registration_db"));
    int fd;
    int rec_size;
    int num_rec = 0;  
    fd = open("student", O_TRUNC | O_RDWR);
    printf("%d\n", fd);
    rec_size = sizeof(struct student);
    printf("%d\n", rec_size);
    write(fd, &rec_size, sizeof(int));
    write(fd, &num_rec, sizeof(int));
    close(fd);

    fd = open("student", O_RDWR);
    int x;
    read(fd, &x, sizeof(int));
    printf("%d\n", x);

    fd = open("admin", O_TRUNC | O_RDWR);
    rec_size = sizeof(struct admin);
    write(fd, &rec_size, sizeof(int));
    write(fd, &num_rec, sizeof(int));
    close(fd);

    fd = open("faculty", O_TRUNC | O_RDWR);
    rec_size = sizeof(struct faculty);
    write(fd, &rec_size, sizeof(int));
    write(fd, &num_rec, sizeof(int));
    close(fd);

    fd = open("enrollment", O_TRUNC | O_RDWR);
    rec_size = sizeof(struct enrollment);
    write(fd, &rec_size, sizeof(int));
    write(fd, &num_rec, sizeof(int));
    close(fd);

    fd = open("teaches", O_TRUNC | O_RDWR);
    rec_size = sizeof(struct teaches);
    write(fd, &rec_size, sizeof(int));
    write(fd, &num_rec, sizeof(int));
    close(fd);


    fd = open("course", O_TRUNC | O_RDWR);
    rec_size = sizeof(struct course);
    write(fd, &rec_size, sizeof(int));
    write(fd, &num_rec, sizeof(int));
    close(fd); 
}
