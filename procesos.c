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

static char **main_envp = NULL;

void EnviromentInit(char *ent[]) {
    main_envp = ent;
    (void)main_envp;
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