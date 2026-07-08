#include <string.h>:wq
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

enum{
	BZISE = 1024,
	MSIZE = 64,
	CSIZE = 65536,
};

typedef struct s_client{
	int	id;
	char	*m;
} t_client;

typedef struct s_server{
	int	sockfd, fd, max_fd, id_fd;
	unsigned int	len;
	fd_set	rfd, wfd, afd;

	t_client	cls[CSIZE};
} t_server;
	

void	fatal_error(){
	write(2, "Fatal error\n", 12);
	exit(1);
}

int extract_message(char **buf, char **msg)
{
        char    *newbuf;
        int     i;

        *msg = 0;
        if (*buf == 0)
                return (0);
        i = 0;
        while ((*buf)[i])
        {
                if ((*buf)[i] == '\n')
                {
                        newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
                        if (newbuf == 0)
                                fatal_error();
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
        char    *newbuf;
        int             len;

        if (buf == 0)
                len = 0;
        else
                len = strlen(buf);
        newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
        if (newbuf == 0)
                fatal_error();
        newbuf[0] = 0;
        if (buf != 0)
                strcat(newbuf, buf);
        free(buf);
        strcat(newbuf, add);
        return (newbuf);
}

void	clean_all(t_server *s)
{
	for (int fd = 0; fd <= s->max_fd; fd++)
	{
		if (FD_ISSET(fd, &s->afd))
		{
			FD_CLR(fd, &s->afd);
			close(fd);
		}
		if (s->cls[fd].m)
			free(s->cls[fd].m);
	}
}

void	sent_to_all(t_server *s, char *msg)
{
	for (int fd = 0; fd <= s->max_fd; fd++)
	{
		if (FD_ISSET(fd, &s->wfd) && fd != s->fd)
			send(fd, msg, strlen(msg), 0);
	}
}

void	register_client(t_server *s)
{
	s->cls[s->fd].id = s->id_fd++;
	s->cls[s->fd].m = NULL;
	FD_SET(s->fd, &s->afd);
	if (s->fd > s->max_fd)
		s->max_fd = s->fd;
	char m[MSIZE + 1];
	bzero(m, MSIZE + 1);
	sprintf(m, "server: client %d just arrived\n", s->cls[s->fd].id);
	sent_to_all(s, m);
}

void	remove_client(t_server *s)
{
	char m[MSIZE + 1];
	bzero(m, MSIZE + 1);
	sprintf(m, "server: client %d just left\n", s->cls[s->fd].id);
	sent_to_all(s, m);
	FD_CLR(s.fd, &s->afd);
	close(s.fd);
	if (s->cls[s->fd].m)
	{
		free(s->cls[s->fd].m);
		s->cls[s->fd].m = NULL;
	}
}

void	handle_client(t_server *s, char *buffer)
{
	char *line = NULL;
	s->cls[s->fd].m = str_join(s->cls[s->fd].m, buffer);
	while (extract_message(&(s->cls[s->fd].m), &line))
	{
		char m[MSIZE + strlen(line) + 1];
		bzero(m, MSIZE + strlen(line) + 1);
		sprintf(m, "client %d: %s", s->cls[s->fd].id, line);
		sent_to_all(s, m);
		free(line);
		line = NULL;
	}
	if (s->cls[s->fd].m[0] == '\0')
	{
		free(s->cls[s->fd].m);
		s->cls[s->fd].m = NULL;
	}
}

int main(int ac, char **av) 
{
        
	if (ac != 2)
	{
		write(2, "Wrong number of arguments\n", 26);
		exit(1);
	}
     	t_server s;
	memset(&s, 0, sizeof(s));
        s.sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (s.sockfd == -1)
		fatal_error();
     	struct sockaddr_in servaddr, cli;
        bzero(&servaddr, sizeof(servaddr));
        servaddr.sin_family = AF_INET;
        servaddr.sin_addr.s_addr = htonl(2130706433); //127.0.0.1
        servaddr.sin_port = htons(atoi(av[1]));
        if ((bind(s.sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0)
                fatal_error();
        if (listen(s.sockfd, 10) != 0)
		fatal_error();
        s.len = sizeof(cli);
        FD_ZERO(&s.afd);
	FD_SET(s.sockfd, &s.afd);
	s.max_fd = s.sockfd;
	s.id_fd = 0;
	while (1)
	{
		s.rfd = s.wfd = s.afd;
		if (select(s.max_fd + 1, &s.rfd, &s.wfd, NULL, NULL) < 0)
		{
			clean_all(&s);
			fatal_error();
		}
		if (FD_ISSET(s.sockfd, &s.rfd))
		{
			s.fd = accept(s.sockfd, (struct sockaddr *)&cli, &len;
			if (s.fd >= 0)
				register_client(&s);
		}
		for (s.fd = 0; s.fd <= s.max_fd; s.fd++)
		{
			if (s.fd == s.sockfd)
				continue ;
			if (FD_ISSET(s.fd, &s.rfd))
			{
				char b[BSIZE];
				int bytes = recv(s.fd, b, BSIZE - 1, 0);
				if (bytes <= 0)
					remove_client(&s);
				else
				{
					b[bytes] = '\0';
					handle_client(&s, b);
				}
			}
		}
	}
	clean_all(&s);
	return (0);	
}
