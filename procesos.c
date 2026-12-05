#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pwd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <time.h>
#include <signal.h>

#include "procesos.h"
#include "path.h"

#define MAXVAR 1024
#define MODO_EJEC   0
#define MODO_PPLANO 1
#define MODO_SPLANO 2

#define EST_ACTIVE   0
#define EST_FINISHED 1
#define EST_SIGNALED 2
#define EST_STOPPED  3

struct SEN { 
    char *nombre; 
    int senal; };

/*las siguientes funciones nos permiten obtener el nombre de una senal a partir
del número y viceversa */
static struct SEN sigstrnum[]={   
	{"HUP", SIGHUP},
	{"INT", SIGINT},
	{"QUIT", SIGQUIT},
	{"ILL", SIGILL}, 
	{"TRAP", SIGTRAP},
	{"ABRT", SIGABRT},
	{"IOT", SIGIOT},
	{"BUS", SIGBUS},
	{"FPE", SIGFPE},
	{"KILL", SIGKILL},
	{"USR1", SIGUSR1},
	{"SEGV", SIGSEGV},
	{"USR2", SIGUSR2}, 
	{"PIPE", SIGPIPE},
	{"ALRM", SIGALRM},
	{"TERM", SIGTERM},
	{"CHLD", SIGCHLD},
	{"CONT", SIGCONT},
	{"STOP", SIGSTOP},
	{"TSTP", SIGTSTP}, 
	{"TTIN", SIGTTIN},
	{"TTOU", SIGTTOU},
	{"URG", SIGURG},
	{"XCPU", SIGXCPU},
	{"XFSZ", SIGXFSZ},
	{"VTALRM", SIGVTALRM},
	{"PROF", SIGPROF},
	{"WINCH", SIGWINCH}, 
	{"IO", SIGIO},
	{"SYS", SIGSYS},
/*senales que no hay en todas partes*/
#ifdef SIGPOLL
	{"POLL", SIGPOLL},
#endif
#ifdef SIGPWR
	{"PWR", SIGPWR},
#endif
#ifdef SIGEMT
	{"EMT", SIGEMT},
#endif
#ifdef SIGINFO
	{"INFO", SIGINFO},
#endif
#ifdef SIGSTKFLT
	{"STKFLT", SIGSTKFLT},
#endif
#ifdef SIGCLD
	{"CLD", SIGCLD},
#endif
#ifdef SIGLOST
	{"LOST", SIGLOST},
#endif
#ifdef SIGCANCEL
	{"CANCEL", SIGCANCEL},
#endif
#ifdef SIGTHAW
	{"THAW", SIGTHAW},
#endif
#ifdef SIGFREEZE
	{"FREEZE", SIGFREEZE},
#endif
#ifdef SIGLWP
	{"LWP", SIGLWP},
#endif
#ifdef SIGWAITING
	{"WAITING", SIGWAITING},
#endif
 	{NULL,-1},
	};    /*fin array sigstrnum */



extern char **environ;
static char **main_envp = NULL;

typedef struct {
    pid_t pid;
    char fecha[32];
    int estado;
    int info_estado;     // Código de salida (exit) o número de señal
    char cmdline[1024];  // Array fijo: free(nodo) libera todo sin fugas
} tProceso;

static LISTASIMPLE LP = {NULL}; // Reutiliza LISTASIMPLE de listasimple.h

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
        BorrarLista(LP);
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

// progspec

static char **ConstruirEntorno(char *tr[], int *indice_prog)
{
    int i = 0, pos;
    char **nuevo_env = NULL;

    // Usa BuscarVariable para detectar [VAR1] [VAR2]...
    while (tr[i] != NULL && BuscarVariable(tr[i], environ) != -1) {
        i++;
    }

    *indice_prog = i;

    if (i == 0) {
        return environ; // Si no hay variables iniciales, hereda todo environ
    }

    if ((nuevo_env = malloc((i + 1) * sizeof(char *))) == NULL) {
        return NULL;
    }

    for (int j = 0; j < i; j++) {
        pos = BuscarVariable(tr[j], environ);
        nuevo_env[j] = environ[pos]; // Apunta directo a "VAR=VALOR" sin copiar
    }
    nuevo_env[i] = NULL;

    return nuevo_env;
}

static int EjecutarProgspec(char *tr[])
{
    int idx_prog = 0;
    char **env_exec;
    char *ruta;

    if (tr == NULL || tr[0] == NULL)
        return -1;

    
    // Extraemos [VAR1] [VAR2]... y localizamos el índice del ejecutable
    env_exec = ConstruirEntorno(tr, &idx_prog);
    if (env_exec == NULL) {
        perror("Imposible construir entorno");
        return -1;
    }

    // Si solo escribieron variables sin ejecutable detrás (ej. "TERM HOME")
    if (tr[idx_prog] == NULL) {
        if (env_exec != environ)
            free(env_exec);
        errno = ENOENT;
        perror("No ejecutado");
        return -1;
    }

    // Usa Ejecutable() de path.c
    ruta = Ejecutable(tr[idx_prog]);

    // Sustituimos la imagen del proceso actual por el nuevo programa
    execve(ruta, &tr[idx_prog], env_exec);

    // Solo se llega aquí si execve falla
    perror("No ejecutado");
    if (env_exec != environ)
        free(env_exec);
    return -1;
}

#define MODO_EJEC   0
#define MODO_PPLANO 1
#define MODO_SPLANO 2

static void AnyadirProcesoSegundoPlano(pid_t pid, char *tr[])
{
    tProceso *p;            // Puntero al nuevo nodo que guardaremos en la lista LP
    time_t ahora;           // Guarda los segundos transcurridos desde 1970 (tiempo Epoch)
    struct tm *tm_info;     // Estructura desglosada con año, mes, día, hora, minuto y segundo

    // Reservamos memoria dinámica en el heap para que el nodo sobreviva al salir de la función
    if ((p = malloc(sizeof(tProceso))) == NULL) {
        perror("Imposible registrar proceso");
        return;
    }

    // Rellenamos los identificadores y el estado inicial exigido por el enunciado
    p->pid = pid;
    p->estado = EST_ACTIVE;
    p->info_estado = 0;

    // Obtenemos la fecha y hora actuales del sistema y las formateamos como texto
    time(&ahora);
    tm_info = localtime(&ahora);
    strftime(p->fecha, sizeof(p->fecha), "%Y/%m/%d %H:%M:%S", tm_info);

    // Reconstruimos la línea de comandos uniendo los trozos de tr[] con espacios
    p->cmdline[0] = '\0';   // Obligatorio: inicializamos la cadena vacía antes de usar strncat
    for (int i = 0; tr[i] != NULL; i++) {
        if (i > 0)
            strncat(p->cmdline, " ", sizeof(p->cmdline) - strlen(p->cmdline) - 1);
        strncat(p->cmdline, tr[i], sizeof(p->cmdline) - strlen(p->cmdline) - 1);
    }

    // Insertamos el puntero 'p' en LP usando AniadirElemento() de listasimple.c
    if (AniadirElemento(LP, p) == -1) {
        perror("Lista de procesos llena");
        free(p);            // Si la lista está llena, liberamos 'p' para no dejar fugas en Valgrind
    }
}

static void LanzarProceso(char *progspec[], int modo, int con_prio, int prio)
{
    pid_t pid; // Guarda el identificador de proceso devuelto por fork()

    // Si no hay programa que ejecutar, salimos
    if (progspec == NULL || progspec[0] == NULL)
        return;

    // Para ejec / ejecpri: se ejecuta sobre el propio shell SIN crear proceso hijo
    if (modo == MODO_EJEC) {
        if (con_prio && setpriority(PRIO_PROCESS, 0, prio) == -1)
            perror("Imposible cambiar prioridad");
        EjecutarProgspec(progspec);
        // Si llega aquí, execve falló: hacemos return (NO exit) para no cerrar el shell
        return;
    }

    // Casos pplano* y splano*: duplicamos el proceso actual con fork()
    if ((pid = fork()) == -1) {
        perror("Imposible crear proceso");
        return;
    }

    // Código que ejecuta exclusivamente el proceso HIJO (pid == 0)
    if (pid == 0) {
        if (con_prio && setpriority(PRIO_PROCESS, 0, prio) == -1)
            perror("Imposible cambiar prioridad");
        EjecutarProgspec(progspec);
        // si execve falla, el hijo debe morir para no duplicar el shell
        exit(EXIT_FAILURE);
    }

    // Código que ejecuta exclusivamente el proceso PADRE (pid > 0)
    if (modo == MODO_PPLANO) {
        waitpid(pid, NULL, 0); // Primer plano: el shell espera a este hijo concreto
    } else if (modo == MODO_SPLANO) {
        AnyadirProcesoSegundoPlano(pid, progspec); // Segundo plano: lo encola y sigue
    }
}

void Cmd_ejec(char *tr[]) { LanzarProceso(tr, MODO_EJEC, 0, 0); }
void Cmd_pplano(char *tr[]) { LanzarProceso(tr, MODO_PPLANO, 0, 0); }
void Cmd_splano(char *tr[]) { LanzarProceso(tr, MODO_SPLANO, 0, 0); }

void Cmd_ejecpri(char *tr[]) {
    if (tr[0] != NULL && tr[1] != NULL)
        LanzarProceso(tr + 1, MODO_EJEC, 1, atoi(tr[0]));
}

void Cmd_pplanopri(char *tr[]) {
    if (tr[0] != NULL && tr[1] != NULL)
        LanzarProceso(tr + 1, MODO_PPLANO, 1, atoi(tr[0]));
}

void Cmd_splanopri(char *tr[]) {
    if (tr[0] != NULL && tr[1] != NULL)
        LanzarProceso(tr + 1, MODO_SPLANO, 1, atoi(tr[0]));
}

static void ActualizarEstadoProceso(tProceso *p)
{
    int wstatus;
    pid_t res;

    if (p == NULL)
        return;

    // waitpid solo reporta una vez la terminación; si ya terminó, no repetir 
    if (p->estado == EST_FINISHED || p->estado == EST_SIGNALED)
        return;

    res = waitpid(p->pid, &wstatus, WNOHANG | WUNTRACED | WCONTINUED);
    if (res == p->pid) {
        if (WIFEXITED(wstatus)) { //salida normall
            p->estado = EST_FINISHED;
            p->info_estado = WEXITSTATUS(wstatus);
        } else if (WIFSIGNALED(wstatus)) { //muerto por una señal. Guardamos el numero de señal
            p->estado = EST_SIGNALED;
            p->info_estado = WTERMSIG(wstatus);
        } else if (WIFSTOPPED(wstatus)) { //pausado por una señal
            p->estado = EST_STOPPED;
            p->info_estado = WSTOPSIG(wstatus);
        } else if (WIFCONTINUED(wstatus)) { //estaba pausado y se reanudo con SIGCONT
            p->estado = EST_ACTIVE;
            p->info_estado = 0;
        }
    }
}

char *NombreSenal(int sen)  /*devuelve el nombre senal a partir de la senal*/ 
{			/* para sitios donde no hay sig2str*/
 int i;
  for (i=0; sigstrnum[i].nombre!=NULL; i++)
  	if (sen==sigstrnum[i].senal)
		return sigstrnum[i].nombre;
 return ("SIGUNKNOWN");
}

void Cmd_jobs(char *tr[]) {
    
    int i, prio;
    tProceso *p;
    (void)tr;

    for (i = 0; (p = (tProceso *)GetElementoAtPos(LP, i)) != NULL; i++) {
        // Consultamos si el proceso cambió de estado antes de imprimirlo
        ActualizarEstadoProceso(p);

        //ponemos errno a 0 antes porque getpriority puede devolver -1 como prioridad válida
        errno = 0;
        prio = getpriority(PRIO_PROCESS, p->pid); //la prioridad se pide al momento porque puede cambiar
        if (prio == -1 && errno != 0) // FALLO
            prio = -1;

        printf("%d %s prio=%d ", (int)p->pid, p->fecha, prio);

        switch (p->estado) {
            case EST_ACTIVE:
                printf("ACTIVE");
                break;
            case EST_FINISHED:
                printf("FINISHED (%d)", p->info_estado);
                break;
            case EST_SIGNALED:
                // NombreSenal convierte el número de señal en su nombre (ej. KILL, TERM)
                printf("SIGNALED (%s)", NombreSenal(p->info_estado));
                break;
            case EST_STOPPED:
                printf("STOPPED (%s)", NombreSenal(p->info_estado));
                break;
        }

        printf(" %s\n", p->cmdline);
    }
}

void Cmd_deljobs(char *tr[]) {
        
    //Flags para los procesos a borrar
    int del_term = 0, del_sig = 0;
    int i=0;
    tProceso *p;

    if (tr[0] == NULL) {
        printf("Uso: deljobs -term|-sig\n");
        return;
    }

    for (i = 0; tr[i] != NULL; i++) {
        if (!strcmp(tr[i], "-term"))
            del_term = 1;
        else if (!strcmp(tr[i], "-sig"))
            del_sig = 1;
        else {
            printf("Uso: deljobs -term|-sig\n");
            return;
        }
    }

    while ((p = (tProceso *)GetElementoAtPos(LP, i)) != NULL) {
        // Actualizamos el estado antes por si terminó sin haber ejecutado 'jobs' primero
        ActualizarEstadoProceso(p);

        if ((del_term && p->estado == EST_FINISHED) ||
            (del_sig && p->estado == EST_SIGNALED)) {
            BorrarElementoAtPos(LP, i);
        } else {
            i++;
        }
    }

}