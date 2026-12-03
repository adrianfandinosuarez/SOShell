#ifndef PROCESOS_H
#define PROCESOS_H

void EnviromentInit(char *envp[]);

void Cmd_fork(char *tr[]);
void Cmd_getuid(char *tr[]);
void Cmd_setuid(char *tr[]);
void Cmd_prio(char *tr[]);
void Cmd_showenv(char *tr[]);
void Cmd_showvar(char *tr[]);
void Cmd_changevar(char *tr[]);

#endif