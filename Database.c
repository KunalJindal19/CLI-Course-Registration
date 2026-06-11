#include "AllHeaders.h"

#define DB_DIRECTORY "course_registration_db"
#define MAX_PARALLEL_CONNECTIONS 10
#define QUERY_LEN 126
#define DB_NAME_LEN 126
#define TABLE_NAME_LEN 126
#define REC_LEN 4096
#define BUFFER_LEN 8192
#define KEY_LEN 4096
#define PORT 1947

int success = 0;
int fail = 1;


int main()
{
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	struct sockaddr_in serv;
	serv.sin_family = AF_INET;
	serv.sin_addr.s_addr = INADDR_ANY;
	serv.sin_port = htons(PORT);
	bind(fd, (struct sockaddr *)&serv, sizeof(serv));
	listen(fd, MAX_PARALLEL_CONNECTIONS);
	while (1)
	{
		struct sockaddr client_socket;
		socklen_t client_socket_len;
		int cli_fd = accept(fd, &client_socket, &client_socket_len);
		if (!fork())
		{
			printf("Client connected!\n");
			char open_db[DB_NAME_LEN];
			strcpy(open_db, "NULL");
			char query[QUERY_LEN]; // add, delete, get, update
			char table[TABLE_NAME_LEN];
			char db[DB_NAME_LEN];
			int ret_val;
			int rec_size;
			int table_fd;
			char record[REC_LEN];
			int present;
			char buffer[BUFFER_LEN];
			struct flock rd_lock;
			rd_lock.l_type = F_RDLCK;
			rd_lock.l_pid = getpid();
			struct flock wr_lock;
			wr_lock.l_type = F_WRLCK;
			wr_lock.l_pid = getpid();
			struct flock un_lock;
			wr_lock.l_type = F_UNLCK;
			wr_lock.l_pid = getpid();
			char key[KEY_LEN];
			int key_size = KEY_LEN * sizeof(char);
			int num_rec;
			while (1)
			{
				ret_val = read(cli_fd, query, QUERY_LEN * sizeof(char));
				if (ret_val == 0)
				{
					close(cli_fd);
					exit(0);
				}
				else if (strcmp(query, "open") == 0)
				{
					ret_val = read(cli_fd, db, DB_NAME_LEN * sizeof(char));
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}
					ret_val = chdir(db);

					if (ret_val == -1)
					{
						write(cli_fd, &fail, sizeof(int));
					}
					else
					{
						strcpy(open_db, db);
						write(cli_fd, &success, sizeof(int));
					}
				}
				else if (strcmp(query, "insert") == 0)
				{
					// read table name to write and open it
					ret_val = read(cli_fd, table, TABLE_NAME_LEN * sizeof(char));
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}

					// read the key
					ret_val = read(cli_fd, key, key_size);
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}

					// if the db is not open error

					if (strcmp(open_db, "NULL") == 0)
					{
						read(cli_fd, buffer, BUFFER_LEN * sizeof(char)); // read everything that the client has sent
						write(cli_fd, &fail, sizeof(int));
						continue;
					}

					// if i have not written the rec size in the table i will report error

					table_fd = open(table, O_RDWR);
					lseek(table_fd, 0, SEEK_SET);
					int t1 = read(table_fd, &rec_size, sizeof(int));
					int t2 = read(table_fd, &num_rec, sizeof(int));
					if (t1 == 0 || t2 == 0)
					{
						read(cli_fd, buffer, BUFFER_LEN * sizeof(char)); // read everything that the client has sent
						write(cli_fd, &fail, sizeof(int));
						continue;
					}


					// read the record to write
					ret_val = read(cli_fd, record, rec_size);
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}
					//check if the record already exists

					rd_lock.l_whence = SEEK_CUR;
                                        rd_lock.l_start = 0;
                                        rd_lock.l_len = sizeof(int) + rec_size + key_size;
                                        un_lock.l_whence = SEEK_CUR;
                                        un_lock.l_len = sizeof(int) + rec_size + key_size;
					int exists = 0;
					int i=1;
                                        while (1)
                                        {
                                                fcntl(table_fd, F_SETLKW, &rd_lock);
                                                if (read(table_fd, &present, sizeof(int)) == 0)
                                                {
                                                        un_lock.l_start = 0;
                                                        fcntl(table_fd, F_SETLKW, &un_lock);
                                                        break;
                                                }
                                                if (present == 0)
                                                {
                                                        lseek(table_fd, rec_size + key_size, SEEK_CUR);
                                                        un_lock.l_start = -1 *(rec_size + key_size + sizeof(int));
                                                        fcntl(table_fd, F_SETLKW, &un_lock);
                                                }
                                                else
                                                {

							char read_key[KEY_LEN];
							read(table_fd, read_key, sizeof(read_key));
                                                        un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
                                                        lseek(table_fd, rec_size, SEEK_CUR);
                                                        fcntl(table_fd, F_SETLKW, &un_lock);
							if (strcmp(read_key, key) == 0){
								exists = 1;
								break;
							}
                                                }
                                        }

					if (exists == 1){
						write(cli_fd, &fail, sizeof(int));
						continue;
					}
					lseek(table_fd, 0, SEEK_SET);
					read(table_fd, buffer, 2*sizeof(int));

					// write the record
					rd_lock.l_whence = SEEK_CUR;
					rd_lock.l_start = 0;
					rd_lock.l_len = sizeof(int) + rec_size + key_size;
					un_lock.l_whence = SEEK_CUR;
					un_lock.l_len = sizeof(int) + rec_size + key_size;
					while (1)
					{
						fcntl(table_fd, F_SETLKW, &rd_lock);
						if (read(table_fd, &present, sizeof(int)) == 0)
						{
							un_lock.l_start = 0;
							fcntl(table_fd, F_SETLKW, &un_lock);
							break;
						}
						if (present == 0)
						{
							lseek(table_fd, -1 * sizeof(int), SEEK_CUR);
							un_lock.l_start = 0;
							fcntl(table_fd, F_SETLKW, &un_lock);
							break;
						}
						else
						{
							un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
							read(table_fd, buffer, rec_size + key_size);
							fcntl(table_fd, F_SETLKW, &un_lock);
						}
					}
					int t = 1;
					wr_lock.l_whence = SEEK_CUR;
					wr_lock.l_start = 0;
					wr_lock.l_len = sizeof(int) + rec_size + key_size;
					write(table_fd, &t, sizeof(int));
					write(table_fd, key, key_size);
					write(table_fd, record, rec_size);
					un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
					fcntl(table_fd, F_SETLKW, &un_lock);

					num_rec++;
					lseek(table_fd, sizeof(int), SEEK_SET);
					wr_lock.l_whence = SEEK_CUR;
					wr_lock.l_start = 0;
					wr_lock.l_len = sizeof(int);
					un_lock.l_whence = SEEK_CUR;
					un_lock.l_start = -1 * sizeof(int);
					un_lock.l_len = sizeof(int);
					fcntl(table_fd, F_SETLKW, &wr_lock);
					write(table_fd, &num_rec, sizeof(int));
					fcntl(table_fd, F_SETLKW, &un_lock);
					close(table_fd);
					// return success to client
					write(cli_fd, &success, sizeof(int));
				}
				else if (strcmp(query, "delete") == 0)
				{
					// read table name to write and open it
					ret_val = read(cli_fd, table, TABLE_NAME_LEN * sizeof(char));
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}
					// read the key
					ret_val = read(cli_fd, key, key_size);
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}
					// check it the db is open
					if (strcmp(open_db, "NULL") == 0)
					{
						write(cli_fd, &fail, sizeof(int));
						continue;
					}

					// if i have not written the rec size in the table i will report error

					table_fd = open(table, O_RDWR);
					lseek(table_fd, 0, SEEK_SET);
					if (!read(table_fd, &rec_size, sizeof(int)) || !read(table_fd, &num_rec, sizeof(int)))
					{
						write(cli_fd, &fail, sizeof(int));
						continue;
					}

					// delete the record
					rd_lock.l_whence = SEEK_CUR;
					rd_lock.l_start = 0;
					rd_lock.l_len = sizeof(int) + rec_size + key_size;
					un_lock.l_whence = SEEK_CUR;
					un_lock.l_len = sizeof(int) + rec_size + key_size;
					char read_key[KEY_LEN];
					strcpy(read_key, "NULL");
					while (1)
					{
						fcntl(table_fd, F_SETLKW, &rd_lock);
						if (read(table_fd, &present, sizeof(int)) == 0)
						{
							un_lock.l_start = 0;
							fcntl(table_fd, F_SETLKW, &un_lock);
							break;
						}
						if (present == 0)
						{
							un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
							lseek(table_fd, rec_size + key_size, SEEK_CUR);
							fcntl(table_fd, F_SETLKW, &un_lock);
							continue;
						}
						read(table_fd, &read_key, key_size);
						if (strcmp(read_key, key) == 0)
						{
							lseek(table_fd, -1 * (sizeof(int) + key_size), SEEK_CUR);
							un_lock.l_start = 0;
							fcntl(table_fd, F_SETLKW, &un_lock);
							break;
						}
						else
						{
							strcpy(read_key, "NULL");
							un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
							read(table_fd, buffer, rec_size);
							fcntl(table_fd, F_SETLKW, &un_lock);
						}
					}
					if (strcmp(read_key, "NULL") != 0)
					{
						wr_lock.l_whence = SEEK_CUR;
						wr_lock.l_start = 0;
						wr_lock.l_len = sizeof(int);
						un_lock.l_start = -1 * sizeof(int);
						un_lock.l_len = sizeof(int);
						int t = 0;
						fcntl(table_fd, F_SETLKW, &wr_lock);
						write(table_fd, &t, sizeof(int));
						fcntl(table_fd, F_SETLKW, &un_lock);
						num_rec--;
						lseek(table_fd, sizeof(int), SEEK_SET);
						wr_lock.l_whence = SEEK_CUR;
						wr_lock.l_start = 0;
						wr_lock.l_len = sizeof(int);
						un_lock.l_whence = SEEK_CUR;
						un_lock.l_start = -1 * sizeof(int);
						un_lock.l_len = sizeof(int);
						fcntl(table_fd, F_SETLKW, &wr_lock);
						write(table_fd, &num_rec, sizeof(int));
						fcntl(table_fd, F_SETLKW, &un_lock);

						close(table_fd);

						// send success to the client
						write(cli_fd, &success, sizeof(int));
					}
					else
					{
						close(table_fd);

						// send failure to the client
						write(cli_fd, &fail, sizeof(int));
					}
				}
				else if (strcmp(query, "select") == 0)
				{
					// read table name to select
					ret_val = read(cli_fd, table, TABLE_NAME_LEN * sizeof(char));
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}
					// read the key
					ret_val = read(cli_fd, key, key_size);
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}
					// check it the db is open
					if (strcmp(open_db, "NULL") == 0)
					{
						write(cli_fd, &fail, sizeof(int));
						continue;
					}

					// if i have not written the rec size in the table i will report error

					table_fd = open(table, O_RDONLY);
					lseek(table_fd, 0, SEEK_SET);
					wr_lock.l_whence = SEEK_SET;
					wr_lock.l_start = 0;
					wr_lock.l_len = 2 * sizeof(int);
					un_lock.l_whence = SEEK_SET;
					un_lock.l_start = 0;
					un_lock.l_len = 2 * sizeof(int);
					fcntl(table_fd, F_SETLKW, &wr_lock);
					int t1 = read(table_fd, &rec_size, sizeof(int));
					int t2 = read(table_fd, &num_rec, sizeof(int));
					if (t1 == 0 || t2 == 0)
					{
						write(cli_fd, &fail, sizeof(int));
						fcntl(table_fd, F_SETLKW, &un_lock);
						continue;
					}
					fcntl(table_fd, F_SETLKW, &un_lock);
					if (strcmp(key, "*") == 0)
					{
						rd_lock.l_whence = SEEK_CUR;
						rd_lock.l_start = 0;
						rd_lock.l_len = sizeof(int) + rec_size + key_size;
						un_lock.l_whence = SEEK_CUR;
						un_lock.l_len = sizeof(int) + rec_size + key_size;
						un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
						if (num_rec == 0)
						{
							close(table_fd);
							write(cli_fd, &num_rec, sizeof(int));
							continue;
						}
						char a[num_rec][rec_size];
						
						for (int i = 0; i < num_rec;)
						{
							fcntl(table_fd, F_SETLKW, &rd_lock);
							if (read(table_fd, &present, sizeof(int)))
							{
								lseek(table_fd, key_size, SEEK_CUR);
								read(table_fd, a[i], rec_size);
								if (present == 1)
									i++;
							}
							fcntl(table_fd, F_SETLKW, &un_lock);
						}

						close(table_fd);
						write(cli_fd, &num_rec, sizeof(int));
						write(cli_fd, a, num_rec * rec_size);
					}
					else
					{
						char a[rec_size];
						rd_lock.l_whence = SEEK_CUR;
						rd_lock.l_start = 0;
						rd_lock.l_len = sizeof(int) + rec_size + key_size;
						un_lock.l_whence = SEEK_CUR;
						un_lock.l_len = sizeof(int) + rec_size + key_size;
						un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
						int stat = 0;
						char read_key[KEY_LEN];
						for (int i = 0; i < num_rec;)
						{
							fcntl(table_fd, F_SETLKW, &rd_lock);
							if (read(table_fd, &present, sizeof(int)))
							{
								read(table_fd, read_key, key_size);
								read(table_fd, a, rec_size);
								if (present == 1)
									i++;
								if (present == 1 && strcmp(read_key, key) == 0)
								{
									stat = 1;
									fcntl(table_fd, F_SETLKW, &un_lock);
									break;
								}
								fcntl(table_fd, F_SETLKW, &un_lock);
							}
							else {

							fcntl(table_fd, F_SETLKW, &un_lock);
							break;
							}
						}

						close(table_fd);
						if (stat == 1)
						{
							write(cli_fd, &success, sizeof(int));
							write(cli_fd, a, rec_size);
						}
						else
							write(cli_fd, &fail, sizeof(int));
					}
				}
				else if (strcmp(query, "update") == 0)
				{
					// read table name to write and open it
					ret_val = read(cli_fd, table, TABLE_NAME_LEN * sizeof(char));
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}

					if (strcmp(open_db, "NULL") == 0)
					{
						write(cli_fd, &fail, sizeof(int));
						continue;
					}

					// if i have not written the rec size in the table i will report error

					table_fd = open(table, O_RDWR);
					lseek(table_fd, 0, SEEK_SET);
					rd_lock.l_whence = SEEK_SET;
					rd_lock.l_start = 0;
					rd_lock.l_len = sizeof(int) + key_size;
					un_lock.l_whence = SEEK_SET;
					un_lock.l_start = 0;
					un_lock.l_len = sizeof(int) + key_size;
					fcntl(table_fd, F_SETLKW, &rd_lock);

					if (!read(table_fd, &rec_size, sizeof(int)) || !read(table_fd, &num_rec, sizeof(int)))
					{
						read(cli_fd, buffer, BUFFER_LEN); // clear whatever client has sent
						write(cli_fd, &fail, sizeof(int));
						fcntl(table_fd, F_SETLKW, &un_lock);
						continue;
					}
					fcntl(table_fd, F_SETLKW, &un_lock);

					// read the key
					ret_val = read(cli_fd, key, key_size);
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}

					// read the updated record
					ret_val = read(cli_fd, record, rec_size);
					if (ret_val == 0)
					{
						close(cli_fd);
						exit(0);
					}

					// update the record
					rd_lock.l_whence = SEEK_CUR;
					rd_lock.l_start = 0;
					rd_lock.l_len = sizeof(int) + rec_size + key_size;
					un_lock.l_whence = SEEK_CUR;
					un_lock.l_len = sizeof(int) + rec_size + key_size;
					char read_key[KEY_LEN];
					strcpy(read_key, "NULL");
					while (1)
					{
						fcntl(table_fd, F_SETLKW, &rd_lock);
						if (read(table_fd, &present, sizeof(int)) == 0)
						{
							un_lock.l_start = 0;
							fcntl(table_fd, F_SETLKW, &un_lock);
							break;
						}
						if (present == 0)
						{
							un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
							lseek(table_fd, rec_size + key_size, SEEK_CUR);
							fcntl(table_fd, F_SETLKW, &un_lock);
							continue;
						}
						read(table_fd, &read_key, key_size);
						if (strcmp(read_key, key) == 0)
						{
							un_lock.l_start = -1 * (sizeof(int) + key_size);
							fcntl(table_fd, F_SETLKW, &un_lock);
							break;
						}
						else
						{
							strcpy(read_key, "NULL");
							un_lock.l_start = -1 * (sizeof(int) + rec_size + key_size);
							read(table_fd, buffer, rec_size);
							fcntl(table_fd, F_SETLKW, &un_lock);
						}
					}
					if (strcmp(read_key, "NULL") != 0)
					{
						wr_lock.l_whence = SEEK_CUR;
						wr_lock.l_start = 0;
						wr_lock.l_len = rec_size;
						un_lock.l_whence = SEEK_CUR;
						un_lock.l_start = -1 * rec_size;
						un_lock.l_len = rec_size;
						fcntl(table_fd, F_SETLKW, &wr_lock);
						write(table_fd, record, rec_size);
						fcntl(table_fd, F_SETLKW, &un_lock);

						close(table_fd);

						// send success to the client
						write(cli_fd, &success, sizeof(int));
					}
					else
					{
						close(table_fd);

						// send failure to the client
						write(cli_fd, &fail, sizeof(int));
					}
				}
				else if (strcmp(query, "exit") == 0)
				{
					printf("Client Disconnected\n");
					close(cli_fd);
				}
			}
		}
		else
		{
			close(cli_fd);
		}
	}
}

