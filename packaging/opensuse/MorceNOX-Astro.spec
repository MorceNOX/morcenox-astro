%global debug_package %{nil}

Name:           MorceNOX-Astro
Version:        0.0.0
Release:        0
Summary:        Traditional Astrology calculation engine and TUI powered by Swiss Ephemeris

License:        GPL-3.0-or-later
Group:          Productivity/Scientific/Astronomy
URL:            https://github.com/MorceNOX/morcenox-astro
Source0:        morcenox-astro-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  gettext-tools
BuildRequires:  ncurses-devel
BuildRequires:  libicu-devel
BuildRequires:  pkgconfig(ncursesw)
BuildRequires:  pkgconfig(icu-uc)
BuildRequires:  hicolor-icon-theme
BuildRequires:  update-desktop-files

%description
MorceNOX-Astro is a terminal-based (ncurses) Traditional Astrology suite written
in C and backed by the Swiss Ephemeris calculation engine. It provides high-precision
astronomical and classical astrological computations following Hellenistic,
Arabic, and Renaissance methodologies.

Core capabilities include:
- Natal and horary/electional chart calculation with multiple house systems
- Classical Fixed Stars catalog (51 objects) with bodily conjunctions,
  declination parallels, local horizon/meridian Parans, and Schaefer-model
  Heliacal phases
- Zodiacal and mundane Primary Directions (with direct/converse arcs,
  parallels, and rapt parallels)
- Solar Return charts with Radix confrontation and fixed star activations
- Traditional Temperament analysis, Planetary Hours, Hyleg/Alcocoden
  determination, and Arabic Parts (Lots)
- Offline timezone resolution via ZoneDetect and embedded SQLite database

%prep
%autosetup -n morcenox-astro-%{version}

%build
%make_build PREFIX=/usr VERSION=%{version}

%install
%make_install PREFIX=/usr

%files
%defattr(-,root,root,-)
%{_bindir}/astro
%{_datadir}/%{name}/
%{_datadir}/locale/*/LC_MESSAGES/*.mo
%{_datadir}/applications/morcenox-astro.desktop
%{_datadir}/icons/hicolor/256x256/apps/morcenox-astro.png

%changelog
* Thu Dec 24 2026 Amilcar Antonio Mesquita Rizk <amilcar.rizk@gmail.com> - 0.0.0
- Initial openSUSE Build Service (OBS) package

