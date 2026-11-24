/* dropbear options for A/UX 3.1 */

/* A/UX has no setresuid()/setresgid() */
#define DROPBEAR_SVR_DROP_PRIVS 0

/* unix socket forwarding needs DROPBEAR_SVR_DROP_PRIVS */
#define DROPBEAR_SVR_LOCALSTREAMFWD 0

/* A/UX's login PATH, plus /usr/local where scp is installed */
#define DROPBEAR_PATH_SSH_PROGRAM "/usr/local/bin/dbclient"
#define DEFAULT_PATH "/bin:/usr/bin:/usr/ucb:/mac/bin:/usr/local/bin"
#define DEFAULT_ROOT_PATH "/bin:/usr/bin:/usr/ucb:/mac/bin:/etc:/usr/etc:/usr/local/sbin:/usr/local/bin"

/* A/UX has no /var/run */
#define DROPBEAR_PIDFILE "/etc/dropbear/dropbear.pid"

/* A/UX sends auth.info to the console, where every login would become an
   alert; as a daemon, logins aren't logged and failures go to
   /usr/adm/messages */
#define LOG_AUTHPRIV LOG_DAEMON

/* OpenSSH's sftp-server, from ports/sftp-server, installed with dropbear */
#define SFTPSERVER_PATH "/usr/local/libexec/sftp-server"
