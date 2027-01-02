Name:       harbour-solarcompass

Summary:    Offline sun position and photographic light planner
Version:    0.1
Release:    1
License:    MIT
URL:        https://github.com/wasserspiegelinfo/solar-compass
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   qt5-qtdeclarative-import-sensors
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5Concurrent)
BuildRequires:  pkgconfig(Qt5Positioning)
BuildRequires:  desktop-file-utils
# NOTE: Rust core + FFI staticlib are prebuilt by 'task engine:rust'.
# qmake links rust/target/aarch64-unknown-linux-gnu/release/libsolar_sailfish_ffi.a

%description
Shows sun position, sunrise/sunset bearings, and photographic golden/blue
hour windows for a selected location and time, fully offline.

%prep
%setup -q -n %{name}-%{version}

%build
%qmake5
%make_build

%install
%qmake5_install

%{__strip} --strip-unneeded %{buildroot}%{_bindir}/%{name}

mkdir -p %{buildroot}%{_datadir}/%{name}
cp -f LICENSE %{buildroot}%{_datadir}/%{name}/LICENSE
cp -f THIRD_PARTY_NOTICES.md %{buildroot}%{_datadir}/%{name}/THIRD_PARTY_NOTICES.md
cp -f LICENSE-SOLUNATUS %{buildroot}%{_datadir}/%{name}/LICENSE-SOLUNATUS

desktop-file-install --delete-original \
    --dir %{buildroot}%{_datadir}/applications \
    %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png

%changelog
* Thu Dec 31 2026 Timo Sulg <timgluz@gmail.com> - 0.1-1
- Initial Sailfish Solar Compass MVP with offline solar position, sunrise/sunset bearings, and golden/blue hour windows
