#!/bin/sh
# Install rsync on A/UX 3.x as /usr/local/bin/rsync.
#
#   sh install.sh       install or upgrade
#   sh install.sh -u    uninstall
#
# Run as root from the unpacked directory.  Files that would be replaced
# are kept as NAME.orig and put back by -u.  rsync's remote shell is
# dbclient (from the dropbear package) unless -e or RSYNC_RSH says otherwise.

PATH=/bin:/usr/bin:/usr/ucb:/etc
export PATH

BIN=/usr/local/bin/rsync
MAN=/usr/local/share/man
MANIFEST=/usr/local/lib/rsync.installed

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

uninstall() {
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
	echo "rsync uninstalled"
}

if [ "$1" = -u ]
then
	uninstall
	exit 0
fi

if [ ! -f $root$BIN ]
then
	echo "install.sh: $root$BIN not found; run this from the unpacked directory" >&2
	exit 1
fi

mkdirs /usr/local/lib
echo "installing rsync:"
put $root$BIN $BIN 755
put $root$MAN/man1/rsync.1 $MAN/man1/rsync.1 644
put $root$MAN/man5/rsyncd.conf.5 $MAN/man5/rsyncd.conf.5 644
