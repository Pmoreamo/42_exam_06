#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

typedef struct s_client
{
	int id;
	char *m;
} t_client;

enum {
	BSIZE = 1024,
	MSIZE = 64,
	CSIZE = 65536
};

void	error(char *msg)
{
	write(2, msg, strlen(msg));
	exit(1);
}

int extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0;
	if (*buf == 0) return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0) 
				error("Fatal error\n");
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

char *str_join(char *buf, char *add)
{
	char	*newbuf;
	int		len;

	if (buf == 0) 
		len = 0;
	else len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0) 
		error("Fatal error\n");
	newbuf[0] = 0;
	if (buf != 0) 
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

void	clean(int max_fd, t_client *cls, fd_set *afd) 
{
	for (int client_fd = 0; client_fd <= max_fd; client_fd++) 
	{
		if (FD_ISSET(client_fd, afd))
		{
			FD_CLR(client_fd, afd);
			close(client_fd);
		}
		if (cls[client_fd].m) free(cls[client_fd].m);
	}
}

void	broadcast(int client_fd, int max_fd, fd_set wfd, char *m) 
{
	for (int broadcast_fd = 0; broadcast_fd <= max_fd; broadcast_fd++)
	{
		if (FD_ISSET(broadcast_fd, &wfd) && broadcast_fd != client_fd)
			send(broadcast_fd, m, strlen(m), 0);
	}
}

int main(int ac, char **av) 
{
	if (ac != 2) error("Wrong number of arguments\n");
	int	sockfd, client_fd, max_fd, id;
	unsigned int	len;
	sockfd = socket(AF_INET, SOCK_STREAM, 0); 
	if (sockfd == -1) error("Fatal error\n");
	struct sockaddr_in servaddr, cli;
	bzero(&servaddr, sizeof(servaddr)); 
	servaddr.sin_family = AF_INET; 
	servaddr.sin_addr.s_addr = htonl(2130706433);
	servaddr.sin_port = htons(atoi(av[1]));
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0) error("Fatal error\n");
	if (listen(sockfd, 10) != 0) error("Fatal error\n");
	len = sizeof(cli);
	t_client	cls[CSIZE];
	memset(cls, 0, sizeof(cls));
	fd_set	afd, rfd, wfd;
        FD_ZERO(&afd);
	FD_SET(sockfd, &afd);
	max_fd = sockfd;
	id = 0;
	while (1) 
	{
		rfd = wfd = afd;
		if (select(max_fd + 1, &rfd, &wfd, NULL, NULL) < 0)
		{
			clean(max_fd, cls, &afd);
			error("Fatal error\n");
		}
		if (FD_ISSET(sockfd, &rfd))
		{
			client_fd = accept(sockfd, (struct sockaddr *)&cli, &len);
			if (client_fd >= 0)
			{
				cls[client_fd].id = id++;
				cls[client_fd].m = NULL;
				FD_SET(client_fd, &afd);
				if (client_fd > max_fd) max_fd = client_fd;
				char m[MSIZE];
				bzero(m, MSIZE);
				sprintf(m, "server: client %d just arrived\n", cls[client_fd].id);
				broadcast(client_fd, max_fd, wfd, m);
			}
		}
		for (client_fd = 0; client_fd <= max_fd; client_fd++)
		{
			if (client_fd == sockfd) continue ;
			if (FD_ISSET(client_fd, &rfd)) 
			{
				char buffer[BSIZE];
				int bytes = recv(client_fd, buffer, BSIZE - 1, 0);
				if (bytes <= 0)
				{
					char m[MSIZE];
					bzero(m, MSIZE);
					sprintf(m, "server: client %d just left\n", cls[client_fd].id);
					broadcast(client_fd, max_fd, wfd, m);
					FD_CLR(client_fd, &afd);
					close(client_fd);
					if (cls[client_fd].m) 
					{
						free(cls[client_fd].m);
						cls[client_fd].m = NULL;
					}
				}
				else 
				{
					buffer[bytes] = '\0';
					char *line = NULL;
					cls[client_fd].m = str_join(cls[client_fd].m, buffer);
					while (extract_message(&(cls[client_fd].m), &line)) 
					{
						char m[MSIZE + strlen(line)];
						bzero(m, MSIZE + strlen(line));
						sprintf(m, "client %d: %s", cls[client_fd].id, line);
						broadcast(client_fd, max_fd, wfd, m);
						free(line);
						line = NULL;
					}
					if (cls[client_fd].m[0] == '\0')
					{
						free(cls[client_fd].m);
						cls[client_fd].m = NULL;
					}		
				}
			}
		}
	}
	clean(max_fd, cls, &afd);
	return (0);		
}
