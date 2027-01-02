TARGET = harbour-solarcompass

CONFIG += sailfishapp c++17
CONFIG += exceptions
QT += concurrent positioning

SOURCES += src/main.cpp \
    src/solarcontroller.cpp \
    src/solarids.cpp \
    src/solarstate.cpp

HEADERS += src/solarcontroller.h \
    src/solarids.h \
    src/solarstate.h

DISTFILES += qml/harbour-solarcompass.qml \
    qml/cover/CoverPage.qml \
    qml/pages/AboutPage.qml \
    qml/pages/CompassPage.qml \
    qml/pages/LocationsPage.qml \
    qml/pages/StartupLocationPage.qml \
    qml/components/CompassDial.qml \
    qml/components/ScheduleIcon.qml \
    qml/components/SolarText.qml \
    rpm/harbour-solarcompass.changes.in \
    rpm/harbour-solarcompass.changes.run.in \
    rpm/harbour-solarcompass.spec \
    translations/*.ts \
    harbour-solarcompass.desktop

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172

# ---- Rust core + Sailfish FFI staticlib (prebuilt) ----
# Cross-compiled in the SDK build engine by `task engine:rust`
# (rust/engine-build.sh), which writes it to rust/target/<triple>/release/
# and regenerates rust/include/. See README.md.

RUST_DIR = $$absolute_path($$PWD/rust)

CARGO_TRIPLE = $$(CARGO_TARGET_TRIPLE)
isEmpty(CARGO_TRIPLE) {
    contains(QMAKE_CXX, .*aarch64.*) {
        CARGO_TRIPLE = aarch64-unknown-linux-gnu
    } else:contains(QMAKE_CXX, .*armv7.*) {
        CARGO_TRIPLE = armv7-unknown-linux-gnueabihf
    } else {
        CARGO_TRIPLE = aarch64-unknown-linux-gnu
    }
}

RUST_INCLUDE = $$RUST_DIR/include
RUST_LIB = $$RUST_DIR/target/$$CARGO_TRIPLE/release/libsolar_sailfish_ffi.a

INCLUDEPATH += $$RUST_INCLUDE

exists($$RUST_LIB) {
    LIBS += $$RUST_LIB -ldl -lpthread -lrt -lm
} else {
    error("$$RUST_LIB not found - run 'task engine:rust' first (see README.md)")
}

CONFIG += sailfishapp_i18n

TRANSLATIONS += translations/harbour-solarcompass-de.ts
