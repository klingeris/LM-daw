/****************************************************************************
** Meta object code from reading C++ file 'TrackContainerView.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.15)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../include/TrackContainerView.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'TrackContainerView.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.15. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_lmms__InstrumentLoaderThread_t {
    QByteArrayData data[1];
    char stringdata0[29];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_lmms__InstrumentLoaderThread_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_lmms__InstrumentLoaderThread_t qt_meta_stringdata_lmms__InstrumentLoaderThread = {
    {
QT_MOC_LITERAL(0, 0, 28) // "lmms::InstrumentLoaderThread"

    },
    "lmms::InstrumentLoaderThread"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_lmms__InstrumentLoaderThread[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       0,    0, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

       0        // eod
};

void lmms::InstrumentLoaderThread::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    (void)_o;
    (void)_id;
    (void)_c;
    (void)_a;
}

QT_INIT_METAOBJECT const QMetaObject lmms::InstrumentLoaderThread::staticMetaObject = { {
    QMetaObject::SuperData::link<QThread::staticMetaObject>(),
    qt_meta_stringdata_lmms__InstrumentLoaderThread.data,
    qt_meta_data_lmms__InstrumentLoaderThread,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *lmms::InstrumentLoaderThread::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *lmms::InstrumentLoaderThread::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_lmms__InstrumentLoaderThread.stringdata0))
        return static_cast<void*>(this);
    return QThread::qt_metacast(_clname);
}

int lmms::InstrumentLoaderThread::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QThread::qt_metacall(_c, _id, _a);
    return _id;
}
struct qt_meta_stringdata_lmms__gui__TrackContainerView_t {
    QByteArrayData data[22];
    char stringdata0[276];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_lmms__gui__TrackContainerView_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_lmms__gui__TrackContainerView_t qt_meta_stringdata_lmms__gui__TrackContainerView = {
    {
QT_MOC_LITERAL(0, 0, 29), // "lmms::gui::TrackContainerView"
QT_MOC_LITERAL(1, 30, 15), // "positionChanged"
QT_MOC_LITERAL(2, 46, 0), // ""
QT_MOC_LITERAL(3, 47, 13), // "lmms::TimePos"
QT_MOC_LITERAL(4, 61, 4), // "_pos"
QT_MOC_LITERAL(5, 66, 15), // "tracksRealigned"
QT_MOC_LITERAL(6, 82, 21), // "trackHeadWidthChanged"
QT_MOC_LITERAL(7, 104, 5), // "width"
QT_MOC_LITERAL(8, 110, 13), // "realignTracks"
QT_MOC_LITERAL(9, 124, 15), // "createTrackView"
QT_MOC_LITERAL(10, 140, 21), // "lmms::gui::TrackView*"
QT_MOC_LITERAL(11, 162, 12), // "lmms::Track*"
QT_MOC_LITERAL(12, 175, 2), // "_t"
QT_MOC_LITERAL(13, 178, 15), // "deleteTrackView"
QT_MOC_LITERAL(14, 194, 3), // "_tv"
QT_MOC_LITERAL(15, 198, 9), // "dropEvent"
QT_MOC_LITERAL(16, 208, 11), // "QDropEvent*"
QT_MOC_LITERAL(17, 220, 3), // "_de"
QT_MOC_LITERAL(18, 224, 14), // "dragEnterEvent"
QT_MOC_LITERAL(19, 239, 16), // "QDragEnterEvent*"
QT_MOC_LITERAL(20, 256, 4), // "_dee"
QT_MOC_LITERAL(21, 261, 14) // "stopRubberBand"

    },
    "lmms::gui::TrackContainerView\0"
    "positionChanged\0\0lmms::TimePos\0_pos\0"
    "tracksRealigned\0trackHeadWidthChanged\0"
    "width\0realignTracks\0createTrackView\0"
    "lmms::gui::TrackView*\0lmms::Track*\0"
    "_t\0deleteTrackView\0_tv\0dropEvent\0"
    "QDropEvent*\0_de\0dragEnterEvent\0"
    "QDragEnterEvent*\0_dee\0stopRubberBand"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_lmms__gui__TrackContainerView[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   59,    2, 0x06 /* Public */,
       5,    0,   62,    2, 0x06 /* Public */,
       6,    1,   63,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       8,    0,   66,    2, 0x0a /* Public */,
       9,    1,   67,    2, 0x0a /* Public */,
      13,    1,   70,    2, 0x0a /* Public */,
      15,    1,   73,    2, 0x0a /* Public */,
      18,    1,   76,    2, 0x0a /* Public */,
      21,    0,   79,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    7,

 // slots: parameters
    QMetaType::Void,
    0x80000000 | 10, 0x80000000 | 11,   12,
    QMetaType::Void, 0x80000000 | 10,   14,
    QMetaType::Void, 0x80000000 | 16,   17,
    QMetaType::Void, 0x80000000 | 19,   20,
    QMetaType::Void,

       0        // eod
};

void lmms::gui::TrackContainerView::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<TrackContainerView *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->positionChanged((*reinterpret_cast< const lmms::TimePos(*)>(_a[1]))); break;
        case 1: _t->tracksRealigned(); break;
        case 2: _t->trackHeadWidthChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 3: _t->realignTracks(); break;
        case 4: { lmms::gui::TrackView* _r = _t->createTrackView((*reinterpret_cast< lmms::Track*(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< lmms::gui::TrackView**>(_a[0]) = std::move(_r); }  break;
        case 5: _t->deleteTrackView((*reinterpret_cast< lmms::gui::TrackView*(*)>(_a[1]))); break;
        case 6: _t->dropEvent((*reinterpret_cast< QDropEvent*(*)>(_a[1]))); break;
        case 7: _t->dragEnterEvent((*reinterpret_cast< QDragEnterEvent*(*)>(_a[1]))); break;
        case 8: _t->stopRubberBand(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (TrackContainerView::*)(const lmms::TimePos & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TrackContainerView::positionChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (TrackContainerView::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TrackContainerView::tracksRealigned)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (TrackContainerView::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TrackContainerView::trackHeadWidthChanged)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject lmms::gui::TrackContainerView::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_lmms__gui__TrackContainerView.data,
    qt_meta_data_lmms__gui__TrackContainerView,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *lmms::gui::TrackContainerView::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *lmms::gui::TrackContainerView::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_lmms__gui__TrackContainerView.stringdata0))
        return static_cast<void*>(this);
    if (!strcmp(_clname, "ModelView"))
        return static_cast< ModelView*>(this);
    if (!strcmp(_clname, "JournallingObject"))
        return static_cast< JournallingObject*>(this);
    if (!strcmp(_clname, "SerializingObjectHook"))
        return static_cast< SerializingObjectHook*>(this);
    return QWidget::qt_metacast(_clname);
}

int lmms::gui::TrackContainerView::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void lmms::gui::TrackContainerView::positionChanged(const lmms::TimePos & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void lmms::gui::TrackContainerView::tracksRealigned()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void lmms::gui::TrackContainerView::trackHeadWidthChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
