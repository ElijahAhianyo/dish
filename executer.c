#include "executer.h"
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

void execute(command_t *command)
{
   int tmpin = dup(0);
   int tmpout = dup(1);
   int fdin = -1;
   

   for(int i= 0; i < command->pipeline_len; i++)
   {
        
        pid_t last_pid = -1;
        char *infile = command->pipeline[i].redir.in_file;
        char *outfile = command->pipeline[i].redir.out_file;
        char *errfile = command->pipeline[i].redir.err_file;

        // resolove input fd
        if(infile)
        {
            fdin = open(infile, O_RDONLY);
            if(fdin < 0) perror("fopen infile");
        }
        else
        {
            if(fdin == -1){
                fdin = dup(tmpin);
            }
        }

        // redirect fdin to stdin
        if(dup2(fdin, 0) < 0)
        { 
            perror("dup2 stdin");
             break;
        }
        close(fdin);

        int fdout;
        if(i == command->pipeline_len - 1)
        {
            // resolve output fd
            if(outfile){
                fdout = open(outfile, O_CREAT | O_WRONLY | O_TRUNC, 0644);
                if(fdout < 0) perror("fopen outfile");
            }
            else
            {
                fdout = dup(tmpout);
            }
            // we're at the last command, so redirect stdout to provied fdout
            if(dup2(1, fdout) < 0) 
            {
                perror("dup2 redir fdout");
                 break;
            }
        }
        else
        {
            // we create a pipe and redirect the read end to stdin (which will be used by the next command)
            // and redirect fdout to the write end
            int fdpipe[2];
            if(pipe(fdpipe) < 0) {
                perror("pipe");
                break;
            }
            fdin = fdpipe[0];
            fdout = fdpipe[1];
        }

        // redirect fdout to stdout
        if(dup2(fdout, 1) < 0) perror("dup2 fdout");
        close(fdout);

        pid_t pid = fork();
        if(pid == 0)
        {
            // child
            char *cmd_name = command->pipeline[i].argv[0];

            if (strcmp(cmd_name, "cat")){
                // #include "cat.h"
            }

            execvp(command->pipeline[i].argv[0], command->pipeline[i].argv);
            perror("execvp");
            exit(1);
        }
        else if (pid < 0)
        {
            perror("fork");
        }
        
        else
        {
            //parent
            last_pid = pid;
        }

        dup2(tmpin, 0);
        dup2(tmpout, 1);

        if(command->background)
        {
            waitpid(last_pid, NULL, 0);
        }
   }

   close(tmpin);
   close(tmpout);
}
