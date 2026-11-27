#!/bin/sh
# Install uhttpd on A/UX 3.x and start it at boot from /etc/inittab, serving
# /usr/local/www on port 80 (CGI programs go in /usr/local/www/cgi-bin).
#
#   sh install.sh       install or upgrade, then start the server
#   sh install.sh -u    stop the server and uninstall
#
# Run as root from the unpacked directory.  An existing index.html in
# /usr/local/www is left alone; the pages in /usr/local/www are kept on
# uninstall.

PATH=/bin:/usr/bin:/usr/ucb:/etc
export PATH

SBIN=/usr/local/sbin/uhttpd
WWW=/usr/local/www
MANIFEST=/usr/local/lib/uhttpd.installed
PORT=80
TAG=http
# init runs its children with umask 0 and no TZ, which CGI programs would inherit
ENTRY="$TAG:2:respawn:/bin/sh -c 'umask 022; TZ=\`cat /etc/TIMEZONE\`; export TZ; exec $SBIN -f -p $PORT -h $WWW' >/dev/null 2>&1	# uhttpd web server"

case $0 in
*/*)	dir=`expr "$0" : '\(.*\)/'` ;;
*)	dir=. ;;
esac
root=$dir/root

case `id` in
"uid=0("*) ;;
*)	echo "install.sh: must be run as root" >&2; exit 1 ;;
esac

# A/UX's sh doesn't restore $1... after a function call, so functions copy
# their arguments into variables first

exists() {
	ls -ld "$1" >/dev/null 2>&1
}

mkdirs() {
	md_dir=
	for md_part in `echo "$1" | tr / ' '`
	do
		md_dir=$md_dir/$md_part
		if [ ! -d $md_dir ]
		then
			mkdir $md_dir || exit 1
			chmod 755 $md_dir
		fi
	done
}

listed() {
	[ -f $MANIFEST ] && grep "^$1\$" $MANIFEST >/dev/null
}

# put SRC DST MODE: install one file, keeping a file we didn't install as DST.orig
put() {
	src=$1 dst=$2 mode=$3
	mkdirs `expr "$dst" : '\(.*\)/'`
	if exists "$dst"
	then
		if listed "$dst" || exists "$dst.orig"
		then
			:
		else
			mv "$dst" "$dst.orig" </dev/null || exit 1
			echo "  kept old $dst as $dst.orig"
		fi
	fi
	# copy then rename, so a running binary can be replaced
	rm -f "$dst.new"
	cp "$src" "$dst.new" || exit 1
	chmod $mode "$dst.new"
	chown root "$dst.new"
	chgrp bin "$dst.new"
	mv "$dst.new" "$dst" </dev/null || exit 1
	listed "$dst" || echo "$dst" >> $MANIFEST
	echo "  $dst"
}

listening() {
	netstat -an | grep "[.:]$PORT  *[^ ]*  *LISTEN" >/dev/null
}

inittab_has_entry() {
	grep "^$TAG:" /etc/inittab >/dev/null
}

# set_entry yes|no: add or remove the inittab entry and have init act on it
# (init stops the server when its entry goes away)
set_entry() {
	se_add=$1
	grep -v "^$TAG:" /etc/inittab > /etc/inittab.new || exit 1
	if [ $se_add = yes ]
	then
		awk '{ print } /^net6:/ && !done { print entry; done = 1 }
			END { if (!done) print entry }' entry="$ENTRY" /etc/inittab.new > /etc/inittab.tmp &&
			mv /etc/inittab.tmp /etc/inittab.new </dev/null || exit 1
	fi
	cat /etc/inittab.new > /etc/inittab && rm -f /etc/inittab.new
	telinit q
}

wait_port_free() {
	wp_n=0
	while listening && [ $wp_n -lt 30 ]
	do
		sleep 1
		wp_n=`expr $wp_n + 1`
	done
}

uninstall() {
	if inittab_has_entry
	then
		set_entry no
		echo "removed the $TAG entry from /etc/inittab"
	fi
	if [ -f $MANIFEST ]
	then
		for f in `cat $MANIFEST`
		do
			rm -f "$f"
			if exists "$f.orig"
			then
				mv "$f.orig" "$f" </dev/null
				echo "  restored $f"
			else
				echo "  removed $f"
			fi
		done
		rm -f $MANIFEST
	fi
	echo "uhttpd uninstalled; the pages in $WWW are still there"
}

if [ "$1" = -u ]
then
	uninstall
	exit 0
fi

if [ ! -f $root$SBIN ]
then
	echo "install.sh: $root$SBIN not found; run this from the unpacked directory" >&2
	exit 1
fi

if inittab_has_entry
then
	upgrade=yes
elif listening
then
	echo "install.sh: another server is listening on port $PORT; stop it first" >&2
	exit 1
fi

mkdirs /usr/local/lib
echo "installing uhttpd:"
put $root$SBIN $SBIN 755
if exists $WWW/index.html
then
	echo "  kept the existing $WWW/index.html"
else
	mkdirs $WWW
	cp $root$WWW/index.html $WWW/index.html || exit 1
	chmod 644 $WWW/index.html
	echo "  $WWW/index.html"
fi

[ -f /etc/inittab.pre-uhttpd ] || cp /etc/inittab /etc/inittab.pre-uhttpd
if [ -n "$upgrade" ]
then
	# stop the old server, then start the new one
	set_entry no
	wait_port_free
	set_entry yes
	echo "restarted the uhttpd server"
else
	set_entry yes
	echo "added the $TAG entry to /etc/inittab and started the server on port $PORT"
fi
