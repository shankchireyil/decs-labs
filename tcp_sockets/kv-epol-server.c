#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h> 
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <errno.h>

#define MAX_EVENTS 16

void error(char *msg)
{
    perror(msg);
    exit(1);
}


int main(int argc, char *argv[])
{
  int sockfd, newsockfd, portno;
  socklen_t clilen;  // Fixed: should be socklen_t, not int
  char buffer[256];
  struct sockaddr_in serv_addr, cli_addr;
  int n;
  int epoll_fd, nfds;
  struct epoll_event events[MAX_EVENTS];
  struct epoll_event ev;
  
  
  if (argc < 2) 
  {
    fprintf(stderr,"ERROR, no port provided\n");
    exit(1);
  }
  
  /* create socket */
  
  sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) 
    error("ERROR opening socket");
  
  /* fill in port number to listen on. IP address can be anything (INADDR_ANY) */
  
  memset(&serv_addr, 0, sizeof(serv_addr));  // Fixed: use memset instead of deprecated bzero
  portno = atoi(argv[1]);
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_addr.s_addr = INADDR_ANY;
  serv_addr.sin_port = htons(portno);
  
  /* bind socket to this port number on this machine */
  
  if (bind(sockfd, (struct sockaddr *) &serv_addr,
	   sizeof(serv_addr)) < 0) 
    error("ERROR on binding");
  
  fcntl(sockfd, F_SETFL, O_NONBLOCK);
  /* listen for incoming connection requests */
  
  listen(sockfd,5);
  clilen = sizeof(cli_addr);
  
  epoll_fd = epoll_create1(0);  // Fixed: use epoll_create1(0) instead of epoll_create(1)
  if (epoll_fd == -1)
    error("ERROR creating epoll");
  
  ev.events = EPOLLIN | EPOLLET;  // Fixed: removed EPOLLOUT for listening socket
  ev.data.fd = sockfd;
  
  if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sockfd, &ev) == -1) 
    error("ERROR epoll ctl");
  
  
  while(1) 
  {
    
    nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
    
    if(nfds == -1) error("ERROR epoll wait");
    
    for (int i = 0; i < nfds; i++) 
    {
      if (events[i].data.fd == sockfd) 
      {
	
        /* accept a new request, create a newsockfd */
        
        while ((newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen)) > 0) 
        {
            printf("New client connected\n");
            
            if (fcntl(newsockfd, F_SETFL, O_NONBLOCK) == -1) {
                perror("fcntl");
                close(newsockfd);
                continue;
            }
            
            ev.events = EPOLLIN | EPOLLET;
            ev.data.fd = newsockfd;
            if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, newsockfd, &ev) == -1) 
            {
                perror("epoll_ctl: client socket");
                close(newsockfd);
            }
        }
        
        if (newsockfd == -1 && errno != EAGAIN && errno != EWOULDBLOCK) 
        {
            error("ERROR on accept");
        }
	
      }
      else if(events[i].events & EPOLLIN) 
      {
	
          /* read message from client */
          
          int client_fd = events[i].data.fd;
          
          while (1) 
          {
            memset(buffer, 0, 256);  // Fixed: use memset instead of bzero
            n = read(client_fd, buffer, 255);
            
            if (n > 0) 
            {
              printf("Client %d: %s", client_fd, buffer);
              
              /* send reply to client */
              const char *reply = "I got your message\n";
              if (write(client_fd, reply, strlen(reply)) < 0) 
              {
                perror("ERROR writing to socket");
              }
            }
            else if (n == 0) {
              /* Client disconnected */
              printf("Client %d disconnected\n", client_fd);
              epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);
              close(client_fd);
              break;
            }
            else {
              /* Error or no more data */
              if (errno != EAGAIN && errno != EWOULDBLOCK) {
                perror("ERROR reading from socket");
                epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);
                close(client_fd);
              }
              break;
            }
          }
	 
      }
    }

  }
  
  // Cleanup (though this code is never reached)
  close(epoll_fd);
  close(sockfd);
  return 0;
}
