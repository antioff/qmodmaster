# qmodmaster.spec - Qt GUI Modbus master (RTU and TCP) with bus monitor,
# packaged for ALT Linux p11 (AltLinux).
#
# NOTE (ASCII header): rpmbuild in ALT checks the beginning of a spec file
# and refuses it ("does not appear to be a specfile") when it contains
# non-ASCII bytes. This English header is therefore kept longer than 1 KiB
# and all detailed comments in Russian follow below it. Do not shorten it
# and do not put Russian text above the line of dashes.
#
# Package summary: QModMaster is a free Qt based Modbus master: it
# reads and writes coils and registers of Modbus RTU (RS-485/RS-232,
# for example the OWEN AC4 USB converter) and Modbus TCP slaves (for
# example via the Hi-Flying serial device servers) and shows all bus
# traffic in a bus monitor window. Upstream is the original author's
# GitHub repository; the last tagged release is 0.5.3-beta.
#
# Upstream: https://github.com/elbarbas/QModMaster (GPL-3.0-or-later).
# The gear repo is a clone of upstream; branch afalina starts at the
# upstream tag and adds only .gear/, README-AFALINA.md and
# update-sources.sh. The tar rule packs the upstream tag.
#
# Build: ~/aflinux/git/RPM/build-gear.sh qmodmaster (hasher p11).
# Update: ./update-sources.sh [-c] (merges the newest upstream tag, sets
# Version and Release, adds a changelog entry, tags the commit).
# Maintainer notes: README-AFALINA.md in this repository.
# -------------------------------------------------------------------------
# Пакет qmodmaster: графический мастер Modbus RTU и TCP с монитором шины
# (виден весь обмен). Для проверки устройств RS-485 через ОВЕН АС4 и
# шлюзы Hi-Flying. Сборка Qt 6 (qmake6), в upstream есть только проект
# qmake, правил установки нет: программа, значок и ярлык ставятся руками.
#
# libmodbus системная (p11 3.1.10). Правки upstream в самой библиотеке для
# монитора шины заменены: программа сама определяет read/write/send/recv и
# видит обмен libmodbus с портом (src/busmonitortap.c, Patch1); %%check
# проверяет, что кадры TCP и RTU видны. QsLog (журнал) в p11 отдельным пакетом нет.
#
# Версия: последний тег upstream v0.5.3-beta, поэтому Release alt0.N
# (beta ниже будущего 0.5.3-alt1).

Name: qmodmaster
Version: 0.5.3
Release: alt0.2.beta
Summary: Qt GUI Modbus master (RTU and TCP) with bus monitor
License: GPL-3.0-or-later
Group: Communications
Url: https://github.com/elbarbas/QModMaster
Packager: antioff <nobody@altlinux.org>

Source0: %name-%version.tar
Source1: qmodmaster.desktop
# Каталог программы (/usr/bin) только для чтения: журнал QModMaster.log
# и настройки qModMaster.ini (upstream пишет их рядом с программой и в
# текущий каталог) перенесены в ~/.config/qModMaster.
Patch0: qmodmaster-config-dir.patch
# system libmodbus, bus monitor without changes in the library
Patch1: qmodmaster-system-libmodbus.patch
Source2: busmonitortap-test.c

BuildRequires(pre): rpm-macros-qt6
BuildRequires: gcc-c++ qt6-base-devel qt6-5compat-devel qt6-tools
BuildRequires: pkg-config libmodbus-devel

%description
QModMaster is a free Qt-based implementation of a Modbus master
application. A graphical user interface allows easy communication with
Modbus RTU and TCP slaves. QModMaster also includes a bus monitor for
examining all traffic on the bus.

%prep
%setup
%patch0 -p1
%patch1 -p1
rm -rf 3rdparty/libmodbus
# Qt 6 требует C++17, а в qModMaster.pro зашит -std=gnu++11
sed -i 's/-std=gnu++11/-std=gnu++17/' qModMaster.pro

%build
%qmake_qt6 qModMaster.pro
%make_build

%install
install -pDm755 qModMaster %buildroot%_bindir/qModMaster
install -pDm644 %SOURCE1 %buildroot%_desktopdir/qmodmaster.desktop
install -pDm644 icons/connect-24.png %buildroot%_iconsdir/hicolor/32x32/apps/qmodmaster.png

%check
gcc %optflags -Isrc $(pkg-config --cflags libmodbus) %SOURCE2 src/busmonitortap.c \
	-o tap-test $(pkg-config --libs libmodbus) -ldl -lutil
./tap-test
nm -D qModMaster | grep -E ' T (read|recv|send|write)$' | wc -l | grep -qx 4

%files
%doc LICENSE README.txt ManModbus
%_bindir/qModMaster
%_desktopdir/qmodmaster.desktop
%_iconsdir/hicolor/32x32/apps/qmodmaster.png

%changelog
* Fri Dec 25 2026 antioff <nobody@altlinux.org> 0.5.3-alt0.2.beta
- Use system libmodbus instead of the bundled modified 3.1.4; the bus monitor
  takes the frames from read/write/send/recv calls of the library.

* Sun Dec 20 2026 antioff <nobody@altlinux.org> 0.5.3-alt0.1.beta
- Initial build for p11 (AltLinux) from upstream tag v0.5.3-beta (Qt 6).
- Log and settings moved to ~/.config/qModMaster.
