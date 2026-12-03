#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pwd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/resource.h>

#include "procesos.h"

#define MAXVAR 1024

extern char **environ;
static char **main_envp = NULL;

void EnviromentInit(char *ent[]) {
    main_envp = ent;
}

int BuscarVariable (char * var, char *e[])  /*busca una variable en el entorno que se le pasa como parametro*/
{                                           /*devuelve la posicion de la variable en el entorno, -1 si no existe*/
  int pos=0;
  char aux[MAXVAR];
  
  strcpy (aux,var);
  strcat (aux,"=");
  
  while (e[pos]!=NULL)
    if (!strncmp(e[pos],aux,strlen(aux)))
      return (pos);
    else 
      pos++;
  errno=ENOENT;   /*no hay tal variable*/
  return(-1);
}

int CambiarVariable(char * var, char * valor, char *e[]) /*cambia una variable en el entorno que se le pasa como parametro*/
{                                                        /*lo hace directamente, no usa putenv*/
  int pos;
  char *aux;
   
  if ((pos=BuscarVariable(var,e))==-1)
    return(-1);
 
  if ((aux=(char *)malloc(strlen(var)+strlen(valor)+2))==NULL)
	return -1;
  strcpy(aux,var);
  strcat(aux,"=");
  strcat(aux,valor);
  e[pos]=aux;
  return (pos);
}

void Cmd_fork (char *tr[])
{
	pid_t pid;
    (void)tr;
	
	if ((pid=fork())==0){
        /*VaciarListaProcesos(&LP); Depende de la implementaciÃģn de cada uno*/
		printf ("ejecutando proceso %d\n", getpid());
	}
	else if (pid!=-1)
		waitpid (pid,NULL,0);
}

void Cmd_getuid (char *tr[]) {
    uid_t real = getuid();
    uid_t efective = geteuid();
    struct passwd *pw_real = getpwuid(real);
    struct passwd *pw_efec = getpwuid(efective);
    (void)tr;

    printf("Credencial real: %d, (%s)\n",
           (int)real, (pw_real != NULL) ? pw_real->pw_name : "desconocido");
    printf("Credencial efectiva: %d, (%s)\n",
           (int)efective, (pw_efec != NULL) ? pw_efec->pw_name : "desconocido");
}

void Cmd_setuid (char *tr[]) {
    uid_t uid;
    struct passwd *pw;

    if (tr[0] == NULL || (!strcmp(tr[0], "-l") && tr[1] == NULL)) {
        Cmd_getuid(tr);
        return;
    }

    if (!strcmp(tr[0], "-l")) {
        if ((pw = getpwnam(tr[1])) == NULL) {
            printf("Usuario no existente %s\n", tr[1]);
            return;
        }
        uid = pw->pw_uid;
    } else {
        uid = (uid_t)atoi(tr[0]);
    }

    if (setuid(uid) == -1) {
        perror("Imposible cambiar credencial");
    }
}

void Cmd_prio (char *tr[]) {
    pid_t pid;
    int prio;
    char msg[128];

    if (tr[0] == NULL) {
        pid = getpid();
    } else {
        pid = (pid_t)atoi(tr[0]);
    }


    if (tr[0] == NULL || tr[1] == NULL) {
        errno = 0;
        prio = getpriority(PRIO_PROCESS, pid);
        if (prio == -1 && errno != 0) {
            snprintf(msg, sizeof(msg), "Imposible obtener prioridad del proceso %d", (int)pid);
            perror(msg);
        }
        printf("Prioridad del proceso %d es %d\n", (int)pid, prio);
    } else {
        if (setpriority(PRIO_PROCESS, pid, atoi(tr[1])) == -1) {
            printf("imposible cambiar la prioridad del proceso  %d:%s\n", (int)pid, strerror(errno));
        }
    }
}

static void ImprimirEntorno(char *env[], const char *nombre_entorno) {
    int i;
    if (env == NULL)
        return;
    for (i = 0; env[i] != NULL; i++)
        printf("%p->%s[%d]=(%p) %s\n",
               (void *)&env[i], nombre_entorno, i, (void *)env[i], env[i]);
}

void Cmd_showenv(char *tr[]) {
    if (tr[0] == NULL) {
        ImprimirEntorno(main_envp, "main arg3");
    } else if (!strcmp(tr[0], "-environ")) {
        ImprimirEntorno(environ, "environ");
    } else if (!strcmp(tr[0], "-addr")) {
        printf("environ:   %p (almacenado en %p)\n", (void *)environ, (void *)&environ);
        printf("main arg3: %p (almacenado en %p)\n", (void *)main_envp, (void *)&main_envp);
    } else {
        printf("Uso: showenv [-environ|-addr]\n");
    }
}

void Cmd_showvar(char *tr[])
{
    int pos;
    char *val_getenv;

    if (tr[0] == NULL) {
        ImprimirEntorno(main_envp, "main arg3");
        return;
    }

    if ((pos = BuscarVariable(tr[0], main_envp)) != -1)
        printf("Con arg3 main %s(%p) @%p\n",
               main_envp[pos], (void *)main_envp[pos], (void *)&main_envp[pos]);

    if ((pos = BuscarVariable(tr[0], environ)) != -1)
        printf("  Con environ %s(%p) @%p\n",
               environ[pos], (void *)environ[pos], (void *)&environ[pos]);

    if ((val_getenv = getenv(tr[0])) != NULL)
        printf("   Con getenv %s(%p)\n",
               val_getenv, (void *)val_getenv);
}

void Cmd_changevar(char *tr[]) {
    char *aux;

    if (tr[0] == NULL || tr[1] == NULL || tr[2] == NULL) {
        printf("Uso: changevar [-a|-e|-p] var valor\n");
        return;
    }

    if (!strcmp(tr[0], "-a")) {
        if (CambiarVariable(tr[1], tr[2], main_envp) == -1)
            perror("Imposible cambiar variable");
    } else if (!strcmp(tr[0], "-e")) {
        if (CambiarVariable(tr[1], tr[2], environ) == -1)
            perror("Imposible cambiar variable");
    } else if (!strcmp(tr[0], "-p")) {
        if ((aux = malloc(strlen(tr[1]) + strlen(tr[2]) + 2)) == NULL) {
            perror("Imposible reservar memoria");
            return;
        }
        sprintf(aux, "%s=%s", tr[1], tr[2]);
        if (putenv(aux) != 0) {
            perror("Imposible cambiar variable");
            free(aux);
        }
    } else {
        printf("Uso: changevar [-a|-e|-p] var valor\n");
    }
}


