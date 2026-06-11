#include "AllHeaders.h"

#define DB_DIRECTORY "course_registration"
#define MAX_PARALLEL_CONNECTIONS 10
#define QUERY_LEN 126
#define DB_NAME_LEN 126
#define TABLE_NAME_LEN 126
#define REC_LEN 4096
#define BUFFER_LEN 8192
#define KEY_LEN 4096
#define USERNAME_SIZE 256
#define PASSWORD_SIZE 256
#define LOCALHOST "127.0.0.1"
#define PORT 1947
#define NAME_MAX 255
#define MAX_NUM_ROWS 100
#define ADMIN_PASSWORD "password"

int success = 0;
int fail = 1;

struct student
{
	int id;
	char name[255];
	char password[255];
	int active;
};

struct admin
{
	int id;
	char name[255];
	char password[255];
};

struct faculty
{
	int id;
	char name[255];
	char password[255];
};

struct course
{
	int id;
	char name[255];
	int hours;
};

struct enrollment
{
	int student_id;
	int course_id;
	struct tm date_and_time;
};

struct teaches
{
	int faculty_id;
	int course_id;
	struct tm date_and_time;
};
void int_to_str2(int x, char *str)
{
	if (x == 0){
		strcpy(str, "0");
		return;
	}
	int i=0;
	for (; x > 0; i++)
	{
		str[i] = (x % 10) + '0';
		x = x / 10;
	}

	str[i] = '\0';
}

void int_to_str(int x, char *str)
{
	int_to_str2(x, str);
}


int str_to_int(char *str)
{
	int ans = 0;
	for (int i = 0, j = 1; i < KEY_LEN - 1; i++, j = j * 10)
	{
		if (str[i] == '\0') break;
		ans = ans + (str[i]-'0') * j;
	}
	return ans;
}

struct tm get_current_datetime() {
    time_t raw_time;
    time(&raw_time);                    
    struct tm *time_info = localtime(&raw_time); 
    return *time_info;                 
}

void print_course(struct course x){
	printf("---------------------------------------------------\nCourse id: %d\nCourse Name:  %s\nCourse hours: %d\n---------------------------------------------------\n", x.id, x.name, x.hours);
}

const char* get_current_datetime_string() {
    static char buffer[100];
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", local);
    return buffer;
}

void tm_to_string(const struct tm *timeinfo, char *buffer, size_t buffer_size) {
    strftime(buffer, buffer_size, "%Y-%m-%d %H:%M:%S", timeinfo);
}

void print_student(struct student stu) {
	printf("---------------------------------------------------\nId: %d\nName: %s\nActive status:%d\n---------------------------------------------------\n", stu.id, stu.name, stu.active);
}

void print_faculty(struct faculty fac) {
	printf("---------------------------------------------------\nId: %d\nName: %s\n---------------------------------------------------\n", fac.id, fac.name);
}


int main()
{
	char db_query[QUERY_LEN];
	int login = -1; //-1 means none 1 means student 2: faculty, 3: admin
	int login_id = -1;
	int key_size = KEY_LEN * sizeof(char);
	char table[TABLE_NAME_LEN];
	char key[KEY_LEN];
	// connect to server
	int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
	struct sockaddr_in server;
	server.sin_family = AF_INET;
	server.sin_addr.s_addr = inet_addr(LOCALHOST);
	server.sin_port = htons(PORT);
	int stat;
	read(socket_fd, &stat, sizeof(int));
	connect(socket_fd, (struct sockaddr *)&server, sizeof(server));
	strcpy(db_query, "open");
	strcpy(table, "course_registration_db");
	write(socket_fd, db_query, QUERY_LEN * sizeof(char));
	write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
	read(socket_fd, &stat, sizeof(int));
	if (stat == success)
		printf("DB opened successfully\n");
	else
	{
		printf("Error: Cant open db\n");
		exit(1);
	}
	// login
	printf("**********************************************************************Welcome to Academia!**************************************************************************************\n");
	int x;
	printf("1. Student\n2. Faculty\n3. Admin\n");
	scanf("%d", &x);
	char password[PASSWORD_SIZE];
	if (x == 1)
	{
		int st_id;
		printf("user id: ");
		scanf("%d", &st_id);
		printf("password: ");
		scanf("%s", password);

		// ask for all the students
		strcpy(db_query, "select");
		strcpy(table, "student");
		strcpy(key, "*");
		write(socket_fd, db_query, QUERY_LEN * sizeof(char));
		write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
		write(socket_fd, key, key_size);
		int numrows;
		read(socket_fd, &numrows, sizeof(int));
		struct student students[numrows];
		read(socket_fd, students, numrows * sizeof(struct student));
		for (int i = 0; i < numrows; i++)
		{
			if (st_id == students[i].id && strcmp(students[i].password, password) == 0)
			{
				login = 1;
				login_id = st_id;
				printf("Logged in successfully\n");
			}
		}
		if (login == -1)
		{
			printf("Error: Cant login\n");
			exit(1);
		}
	}

	else if (x == 2)
	{
		int fac_id;
		printf("user id: ");
		scanf("%d", &fac_id);
		printf("password: ");
		scanf("%s", password);

		// ask for all the faculties
		strcpy(db_query, "select");
		strcpy(table, "faculty");
		strcpy(key, "*");
		write(socket_fd, db_query, QUERY_LEN * sizeof(char));
		write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
		write(socket_fd, key, key_size);
		int numrows;
		read(socket_fd, &numrows, sizeof(int));
		struct faculty faculties[numrows];
		read(socket_fd, faculties, numrows * sizeof(struct faculty));
		for (int i = 0; i < numrows; i++)
		{
			if (fac_id == faculties[i].id && strcmp(faculties[i].password, password) == 0)
			{
				login = 2;
				login_id = fac_id;
				printf("Logged in successfully\n");
			}
		}
		if (login == -1)
		{
			printf("Error: Cant login\n");
			exit(1);
		}
	}
	else if (x == 3)
	{
		printf("password: ");
		scanf("%s", password);
		if (strcmp(password, ADMIN_PASSWORD) == 0) {
			printf("Logged in successfully\n");
			login = 3;
		}
		else {
			printf("Wrong password\n");
			exit(1);
		}
	}
	else
	{
		printf("Error: invalid option\n");
		exit(1);
	}

	if (login == -1)
		exit(1);
	else if (login == 1)
		while (1)
		{ // student
			printf("\n***************************************************\n1. View all courses\n2. Enroll\n3. Unenroll\n4. View Enrolled course details\n5. Change password\n6. Logout and exit\n***************************************************\n");
			int query;
			scanf("%d", &query);
			struct student st;
			strcpy(db_query, "select");
			strcpy(table, "student");
			int_to_str(login_id, key);
			write(socket_fd, db_query, sizeof(db_query));
                        write(socket_fd, table, sizeof(table));
                        write(socket_fd, key, sizeof(key));
			int stat;
			read(socket_fd, &stat, sizeof(int));
			if (stat == fail) {
				printf("Error: student not found\n");
				exit(1);
			}
			read(socket_fd, &st, sizeof(st));
			if (st.active==0) printf("Error: Student Deactivated by the admin\n");
			else if (query == 1)
			{
				strcpy(db_query, "select");
				strcpy(table, "course");
				strcpy(key, "*");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if  (numrows == 0){
					printf("\n");
				}
				else {
					struct course course;
					for (int i=0; i<numrows; i++){
						read(socket_fd, &course, sizeof(struct course));
						print_course(course);
					}
				}
			}
			else if (query == 2)
			{
				int numrows;
				int id;
				printf("Course id: ");
				scanf("%d", &id);
				int_to_str(id, key);
				strcpy(db_query, "select");
				strcpy(table, "course");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				read(socket_fd, &numrows, sizeof(int));
				if (numrows == fail) {
					printf("Error\n");
					continue;
				}
				struct course course;
				read(socket_fd, &course, sizeof(course));


				struct enrollment enrollment;
				enrollment.course_id = id;
				enrollment.student_id = login_id;
				enrollment.date_and_time = get_current_datetime();
				int_to_str2(id, key);
				char temp[100];
				int_to_str2(login_id, temp);
				strcat(key, temp);
				strcpy(db_query, "insert");
				strcpy(table, "enrollment");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &enrollment, sizeof(enrollment));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success){
					printf("Enrollment successful\n");
				}
				else printf("Error\n");
			}
			else if (query == 3)
			{
				int id;
                                printf("Course id: ");
                                scanf("%d", &id);
                                int_to_str2(id, key);
				char temp[100];
				int_to_str2(login_id, temp);
				strcat(key, temp);
                                strcpy(db_query, "delete");
                                strcpy(table, "enrollment");
                                write(socket_fd, db_query, sizeof(db_query));
                                write(socket_fd, table, sizeof(table));
                                write(socket_fd, key, sizeof(key));
                                read(socket_fd, &stat, sizeof(int));
                                if (stat == fail) {
                                        printf("Error\n");
                                }
				else printf("Success\n");
			}
			else if (query == 4)
			{
				strcpy(db_query, "select");
				strcpy(table, "enrollment");
				strcpy(key, "*");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if  (numrows == 0){
				}
				else {
					struct enrollment enrollment[numrows];
					read(socket_fd, enrollment, sizeof(enrollment));
					for (int i=0; i<numrows; i++){
						if (enrollment[i].student_id == login_id){
							strcpy(db_query, "select");
							strcpy(table, "course");
							int_to_str(enrollment[i].course_id, key);
							write(socket_fd, db_query, sizeof(db_query));
							write(socket_fd, table, sizeof(table));
							write(socket_fd, key, sizeof(key));
							int numrows;
							read(socket_fd, &numrows, sizeof(int));
							if  (numrows == fail){
								printf("Error\n");
							}
							else {
								struct course course;
								read(socket_fd, &course, sizeof(struct course));
								print_course(course);
							}
						}
					}
				}
			}
			else if (query == 5)
			{
				printf("New password: ");
				char pass[PASSWORD_SIZE];
				scanf("%s", pass);
				struct student stu;
				strcpy(db_query, "select");
				strcpy(table, "student");
				int_to_str(login_id, key);
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if  (numrows == fail){
					printf("Error\n");
					continue;
				}
				else {
					read(socket_fd, &stu, sizeof(struct student));
				}
				strcpy(stu.password, pass);
				strcpy(db_query, "update");
				strcpy(table, "student");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &stu, sizeof(stu));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success) printf("Success\n");
				else printf("Error\n");
			}
			else if (query == 6)
			{
				break;
			}
			else
			{
				printf("Invalid query\n");
			}
		}
	else if (login == 2)
		while (1)
		{ // faculty
			printf("\n***************************************************\n1. View offering courses\n2. Add course\n3. Remove Course\n4. Update Course\n5. Change password\n6. Logout and exit\n***************************************************\n");
			int query;
			scanf("%d", &query);
			if (query == 1)
			{
				strcpy(db_query, "select");
				strcpy(table, "teaches");
				strcpy(key, "*");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if  (numrows == 0){
					printf("\n");
				}
				else {
					strcpy(table, "course");
					struct teaches teaches[numrows];
					read(socket_fd, teaches, sizeof(teaches));
					for (int i=0; i<numrows; i++){
						if (teaches[i].faculty_id == login_id) {
							int_to_str(teaches[i].course_id, key);
							write(socket_fd, db_query, sizeof(db_query));
							write(socket_fd, table, sizeof(table));
							write(socket_fd, key, sizeof(key));
							struct course course;
							int x;
							read(socket_fd, &x, sizeof(int));
							if (x == fail){
								printf("Error\n");
							}
							else {
								read (socket_fd, &course, sizeof(struct course));
								print_course(course);
							}
						}
					}
				}
			}
			else if (query == 2)
			{
				struct course course;
				printf("Course Id: ");
				scanf("%d", &course.id);
				printf("Course Name: ");
				scanf("%s", course.name);
				printf("Course Hours: ");
				scanf("%d", &course.hours);
				strcpy(db_query, "select");
				strcpy(table, "course");
				int_to_str(course.id, key);
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				read(socket_fd, &stat, sizeof(int));
				strcpy(db_query, "insert");
				if (stat == fail){
					write(socket_fd, db_query, sizeof(db_query));
					write(socket_fd, table, sizeof(table));
					write(socket_fd, key, sizeof(key));
					write(socket_fd, &course, sizeof(struct course));
					read(socket_fd, &stat, sizeof(int));

					if (stat == fail){
						printf("Error\n");
						continue;
					}
				}
				else read(socket_fd, &course, sizeof(struct course));


				struct teaches teaches;
				teaches.faculty_id = login_id;
				teaches.course_id = course.id;
				teaches.date_and_time = get_current_datetime();
				
				char temp[100];
				int_to_str2(login_id, key);
				int_to_str2(course.id, temp);
				strcat(key, temp);

				strcpy(table, "teaches");
				write(socket_fd, db_query, sizeof(db_query));
                                write(socket_fd, table, sizeof(table));
                                write(socket_fd, key, sizeof(key));
                                write(socket_fd, &teaches, sizeof(struct teaches));
                                read(socket_fd, &stat, sizeof(int));

				if (stat == success) printf("Added successfully\n");
				else printf("Error\n");
			}
			else if (query == 3)
			{
				int id;
				int numrows;
				struct course course;
				printf("course Id: ");
				scanf("%d", &id);
				strcpy(db_query, "delete");
				int_to_str2(login_id, key);
				char temp[100];
				int_to_str2(id, temp);
				strcat(key, temp);

				//Remove from teaches
				strcpy(table, "teaches");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				read(socket_fd, &stat, sizeof(int));
				if (stat == fail){
					printf("Error\n");
					continue;
				}
				// check if some other faculty is teacing it or not

				strcpy(db_query, "select");
				strcpy(table, "teaches");
				strcpy(key, "*");
				write(socket_fd, db_query, sizeof(db_query));
                                write(socket_fd, table, sizeof(table));
                                write(socket_fd, key, sizeof(key));
				read(socket_fd, &numrows, sizeof(int));
				int flag = 0;
				if (numrows > 0){
					struct teaches teaches[numrows];
					read(socket_fd, teaches, sizeof(teaches));
					for (int i=0; i<numrows; i++) if (teaches[i].course_id == id) flag = 1;
				}
				if (flag == 1) {  //if some other faculty teaches this course donot remove it from course and enrollment table
					printf("Success\n");
					continue;
				}
				//remove from course
				strcpy(db_query, "delete");
				strcpy(table, "course");
				int_to_str(id, key);
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				read(socket_fd, &stat, sizeof(int));
				if (stat == fail){
					printf("Error\n");
					continue;
				}

				//remove from enrollments
				strcpy(db_query, "select");
				strcpy(table, "enrollment");
				strcpy(key, "*");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				read(socket_fd, &numrows, sizeof(int));
				if (numrows == 0){
					printf("Success\n");
					
				}
				else {
					int flag = 0;
					struct enrollment enrollment[numrows];
					read(socket_fd, enrollment, sizeof(enrollment));
					strcpy(db_query, "delete");
					for (int i=0; i<numrows; i++) if (enrollment[i].course_id == id){
						int_to_str2(id, key);
                                		char temp[100];
                                		int_to_str2(enrollment[i].student_id, temp);
                                		strcat(key, temp);
						write(socket_fd, db_query, sizeof(db_query));
                                		write(socket_fd, table, sizeof(table));
		                                write(socket_fd, key, sizeof(key));
                		                read(socket_fd, &stat, sizeof(int));
                                		if (stat == fail){
							flag = 1;
							break;
                                		}
					}
					if (flag== 0) printf("Success\n");
					else printf("Error\n");

				}

			}
			else if (query == 4)
			{
				int id;
				char name[NAME_MAX];
				int hours;
				printf("course id: ");
				scanf("%d", &id);
				printf("course updated name: ");
				scanf("%s", name);
				printf("course updated hours: ");
				scanf("%d", &hours);
				struct course course;
				strcpy(course.name, name);
				course.hours = hours;
				course.id = id;
				strcpy(db_query, "update");
				strcpy(table, "course");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				int_to_str(id, key);
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &course, sizeof(course));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success) printf("Success\n");
				else printf("Error\n");
			}
			else if (query == 5)
			{
				printf("New password: ");
				char pass[PASSWORD_SIZE];
				scanf("%s", pass);
				struct faculty fac;
				strcpy(db_query, "select");
				strcpy(table, "faculty");
				int_to_str(login_id, key);
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if  (numrows == fail){
					printf("Error\n");
					continue;
				}
				else {
					read(socket_fd, &fac, sizeof(struct faculty));
				}
				strcpy(fac.password, pass);
				strcpy(db_query, "update");
				strcpy(table, "faculty");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &fac, sizeof(fac));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success) printf("Success\n");
				else printf("Error\n");
			}
			else if (query == 6)
			{
				break;
			}
			else
			{
				printf("Invalid query\n");
			}
		}
	else
		while (1)
		{ // admin
			printf("\n***************************************************\n1. Add Student\n2. View Student Details\n3. Add Faculty\n4. View Faculty details\n5. Activate Student\n6. Block Student\n7. Modify Student Details\n8. Modify Faculty Details\n9. Logout and exit\n***************************************************\n");
			int query;
			scanf("%d", &query);
			if (query == 1)
			{
				int id;
				char user[USERNAME_SIZE];
				char pass[PASSWORD_SIZE];
				printf("Student Id: ");
				scanf("%d", &id);
				printf("Student Name: ");
				scanf("%s", user);
				printf("Student Password: ");
				scanf("%s", pass);
				strcpy(db_query, "select");
				strcpy(table, "student");
				int_to_str(id, key);
				int c = write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if (numrows == success){
					printf("Error: Student already exists\n");
					struct student temp;
					read(socket_fd, &temp, sizeof(temp));
					continue;
				}
				strcpy(db_query, "insert");
				struct student val;
				val.id = id;
				strcpy(val.name, user);
				strcpy(val.password, pass);
				int_to_str(id, key);
				val.active = 1;
				write(socket_fd, db_query, QUERY_LEN * sizeof(char));
				write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
				write(socket_fd, key, key_size);
				write(socket_fd, &val, sizeof(val));
				int stat;
				read(socket_fd, &stat, sizeof(int));
				if (stat == success)
					printf("Success\n");
				else
					printf("Error\n");

			}
			else if (query == 2)
			{
				int id;
				printf("Student id: ");
				scanf("%d", &id);
				strcpy(db_query, "select");
				strcpy(table, "student");
				int_to_str(id, key);
				write(socket_fd, db_query, QUERY_LEN * sizeof(char));
				write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if (numrows == fail){
					printf("Error: student doesnot exist\n");
					continue;
				}
				else {
					struct student stu;
					read(socket_fd, &stu, sizeof(stu));
					print_student(stu);
				}
			}
			else if (query == 3)
			{
				int id;
				char user[USERNAME_SIZE];
				char pass[PASSWORD_SIZE];
				printf("Faculty Id: ");
				scanf("%d", &id);
				printf("Faculty Name: ");
				scanf("%s", user);
				printf("Faculty Password: ");
				scanf("%s", pass);
				strcpy(db_query, "select");
				strcpy(table, "faculty");
				int_to_str(id, key);
				write(socket_fd, db_query, QUERY_LEN * sizeof(char));
				write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
				write(socket_fd, key, key_size);
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if (numrows == success){
					printf("Error: faculty already exists\n");
					struct faculty temp;
                                        read(socket_fd, &temp, sizeof(temp));
					continue;
				}
				strcpy(db_query, "insert");
				struct faculty val;
				val.id = id;
				strcpy(val.name, user);
				strcpy(val.password, pass);
				int_to_str(id, key);
				write(socket_fd, db_query, QUERY_LEN * sizeof(char));
				write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
				write(socket_fd, key, key_size);
				write(socket_fd, &val, sizeof(val));
				int stat;
				read(socket_fd, &stat, sizeof(int));
				if (stat == success)
					printf("Success\n");
				else
					printf("Error: %d\n", stat);
			}
			else if (query == 4)
			{
				int id;
				printf("faculty id: ");
				scanf("%d", &id);
				strcpy(db_query, "select");
				strcpy(table, "faculty");
				int_to_str(id, key);
				write(socket_fd, db_query, QUERY_LEN * sizeof(char));
				write(socket_fd, table, TABLE_NAME_LEN * sizeof(char));
				write(socket_fd, key, key_size);
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if (numrows == fail){
					printf("Error: faculty doesnot exist\n");
					continue;
				}
				else {
					struct faculty fac;
					read(socket_fd, &fac, sizeof(fac));
					print_faculty(fac);
				}
			}
			else if (query == 5)
			{
				int id;
				printf("id: ");
				scanf("%d", &id);
				struct student stu;
				strcpy(db_query, "select");
				strcpy(table, "student");
				int_to_str(id, key);
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if  (numrows == fail){
					printf("Error\n");
					continue;
				}
				else {
					read(socket_fd, &stu, sizeof(struct student));
				}
				stu.active = 1;
				strcpy(db_query, "update");
				strcpy(table, "student");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &stu, sizeof(stu));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success) printf("Success\n");
				else printf("Error\n");
			}
			else if (query == 6)
			{
				int id;
				printf("id: ");
				scanf("%d", &id);
				struct student stu;
				strcpy(db_query, "select");
				strcpy(table, "student");
				int_to_str(id, key);
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				int numrows;
				read(socket_fd, &numrows, sizeof(int));
				if  (numrows == fail){
					printf("Error\n");
					continue;
				}
				else {
					read(socket_fd, &stu, sizeof(struct student));
				}
				stu.active = 0;
				strcpy(db_query, "update");
				strcpy(table, "student");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &stu, sizeof(stu));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success) printf("Success\n");
				else printf("Error\n");
			}
			else if (query == 7)
			{
				int id;
				char name[NAME_MAX];
				char password[PASSWORD_SIZE];
				int active;
				printf("id: ");
				scanf("%d", &id);
				printf("name: ");
				scanf("%s", name);
				printf("password: ");
				scanf("%s", password);
				printf("active status (1 or 0): ");
				scanf("%d", &active);
				struct student stu;
				strcpy(stu.name, name);
				strcpy(stu.password, password);
				stu.id = id;
				stu.active = active;
				int_to_str(id, key);
				strcpy(db_query, "update");
				strcpy(table, "student");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &stu, sizeof(stu));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success) printf("Success\n");
				else printf("Error\n");
			}
			else if (query == 8)
			{
				int id;
				char name[NAME_MAX];
				char password[PASSWORD_SIZE];
				printf("id: ");
				scanf("%d", &id);
				printf("name: ");
				scanf("%s", name);
				printf("password: ");
				scanf("%s", password);
				struct faculty fac;
				strcpy(fac.name, name);
				strcpy(fac.password, password);
				fac.id = id;
				int_to_str(id, key);
				strcpy(db_query, "update");
				strcpy(table, "faculty");
				write(socket_fd, db_query, sizeof(db_query));
				write(socket_fd, table, sizeof(table));
				write(socket_fd, key, sizeof(key));
				write(socket_fd, &fac, sizeof(fac));
				read(socket_fd, &stat, sizeof(int));
				if (stat == success) printf("Success\n");
				else printf("Error\n");
			}
			else if (query == 9)
			{
				break;
			}
			else
			{
				printf("Error: Invalid query\n");
			}
		}
	login = -1;
	close(socket_fd);
}

