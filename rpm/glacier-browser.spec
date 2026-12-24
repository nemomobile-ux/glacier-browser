Name:       glacier-browser
Summary:    Web browser for Glacier UX
Version:    0.1.2
Release:    1
Group:      Applications/Internet
License:    GPLv2
URL:        https://github.com/nemomobile-ux/glacier-browser
Source0:    %{name}-%{version}.tar.bz2

Requires:   libglacierapp >= 1.2.14
Requires:   qt6-qtquickcontrols-nemo
Requires:   qt6-qtwebengine

BuildRequires:  cmake
BuildRequires:  desktop-file-utils
BuildRequires:  pkgconfig(glacierapp) >= 1.2.14
BuildRequires:  pkgconfig(Qt6Core)
BuildRequires:  pkgconfig(Qt6Gui)
BuildRequires:  pkgconfig(Qt6Qml)
BuildRequires:  pkgconfig(Qt6Quick)
BuildRequires:  pkgconfig(Qt6Network)
BuildRequires:  pkgconfig(Qt6Sql)
BuildRequires:  pkgconfig(Qt6DBus)
BuildRequires:  pkgconfig(Qt6WebEngineQuick)
BuildRequires:  pkgconfig(nemotransferengine-qt6)
BuildRequires:  qt6-linguist

%description
Default web browser for Glacier UX.

%prep
%setup -q -n %{name}-%{version}

%build
%cmake \
    -DCMAKE_BUILD_TYPE=Release
%cmake_build

%install
%cmake_install

desktop-file-install --delete-original \
    --dir %{buildroot}%{_datadir}/applications \
    %{buildroot}%{_datadir}/applications/%{name}.desktop

%files
%defattr(-,root,root,-)
%license LICENSE
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/dbus-1/services/org.glacier.glacier_browser.service
