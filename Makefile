
disable-netbt.exe:	disable-netbt.c manifest.res version.res
	x86_64-w64-mingw32-gcc disable-netbt.c manifest.res version.res -o disable-netbt.exe -lole32 -Wl,--subsystem,windows

manifest.res:		manifest.rc manifest.xml
	x86_64-w64-mingw32-windres manifest.rc -O coff -o manifest.res

version.res:	version.rc
	x86_64-w64-mingw32-windres version.rc -O coff -o version.res

clean:
	rm -f disable-netbt.exe *.o *.res disable-netbt.zip

run:	disable-netbt.exe
	WINEDEBUG=fixme-font wine64 ./disable-netbt.exe

zip:	disable-netbt.exe
	zip -e disable-netbt.zip disable-netbt.exe disable-netbt.c version.rc manifest.rc manifest.xml Makefile
