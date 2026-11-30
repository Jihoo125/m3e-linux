/****************************************************************************
** Meta object code from reading C++ file 'install_backend.hpp'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.2.4)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../apps/matinstall/install_backend.hpp"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'install_backend.hpp' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.2.4. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_mat__InstallBackend_t {
    const uint offsetsAndSize[80];
    char stringdata0[431];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(offsetof(qt_meta_stringdata_mat__InstallBackend_t, stringdata0) + ofs), len 
static const qt_meta_stringdata_mat__InstallBackend_t qt_meta_stringdata_mat__InstallBackend = {
    {
QT_MOC_LITERAL(0, 19), // "mat::InstallBackend"
QT_MOC_LITERAL(20, 12), // "disksChanged"
QT_MOC_LITERAL(33, 0), // ""
QT_MOC_LITERAL(34, 16), // "confirmedChanged"
QT_MOC_LITERAL(51, 17), // "installingChanged"
QT_MOC_LITERAL(69, 11), // "planChanged"
QT_MOC_LITERAL(81, 19), // "installErrorChanged"
QT_MOC_LITERAL(101, 10), // "logChanged"
QT_MOC_LITERAL(112, 13), // "resultChanged"
QT_MOC_LITERAL(126, 9), // "appendLog"
QT_MOC_LITERAL(136, 4), // "line"
QT_MOC_LITERAL(141, 8), // "finished"
QT_MOC_LITERAL(150, 7), // "success"
QT_MOC_LITERAL(158, 7), // "message"
QT_MOC_LITERAL(166, 14), // "enumerateDisks"
QT_MOC_LITERAL(181, 14), // "detectFirmware"
QT_MOC_LITERAL(196, 4), // "plan"
QT_MOC_LITERAL(201, 8), // "hostname"
QT_MOC_LITERAL(210, 8), // "username"
QT_MOC_LITERAL(219, 8), // "password"
QT_MOC_LITERAL(228, 8), // "diskPath"
QT_MOC_LITERAL(237, 10), // "filesystem"
QT_MOC_LITERAL(248, 7), // "install"
QT_MOC_LITERAL(256, 13), // "adminPassword"
QT_MOC_LITERAL(270, 6), // "reboot"
QT_MOC_LITERAL(277, 10), // "formatSize"
QT_MOC_LITERAL(288, 5), // "bytes"
QT_MOC_LITERAL(294, 5), // "disks"
QT_MOC_LITERAL(300, 8), // "firmware"
QT_MOC_LITERAL(309, 10), // "sourcePath"
QT_MOC_LITERAL(320, 13), // "runningAsRoot"
QT_MOC_LITERAL(334, 9), // "confirmed"
QT_MOC_LITERAL(344, 10), // "installing"
QT_MOC_LITERAL(355, 7), // "hasPlan"
QT_MOC_LITERAL(363, 8), // "planJson"
QT_MOC_LITERAL(372, 9), // "planError"
QT_MOC_LITERAL(382, 12), // "installError"
QT_MOC_LITERAL(395, 7), // "logText"
QT_MOC_LITERAL(403, 13), // "resultSuccess"
QT_MOC_LITERAL(417, 13) // "resultMessage"

    },
    "mat::InstallBackend\0disksChanged\0\0"
    "confirmedChanged\0installingChanged\0"
    "planChanged\0installErrorChanged\0"
    "logChanged\0resultChanged\0appendLog\0"
    "line\0finished\0success\0message\0"
    "enumerateDisks\0detectFirmware\0plan\0"
    "hostname\0username\0password\0diskPath\0"
    "filesystem\0install\0adminPassword\0"
    "reboot\0formatSize\0bytes\0disks\0firmware\0"
    "sourcePath\0runningAsRoot\0confirmed\0"
    "installing\0hasPlan\0planJson\0planError\0"
    "installError\0logText\0resultSuccess\0"
    "resultMessage"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_mat__InstallBackend[] = {

 // content:
      10,       // revision
       0,       // classname
       0,    0, // classinfo
      16,   14, // methods
      13,  146, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       9,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,  110,    2, 0x06,   14 /* Public */,
       3,    0,  111,    2, 0x06,   15 /* Public */,
       4,    0,  112,    2, 0x06,   16 /* Public */,
       5,    0,  113,    2, 0x06,   17 /* Public */,
       6,    0,  114,    2, 0x06,   18 /* Public */,
       7,    0,  115,    2, 0x06,   19 /* Public */,
       8,    0,  116,    2, 0x06,   20 /* Public */,
       9,    1,  117,    2, 0x06,   21 /* Public */,
      11,    2,  120,    2, 0x06,   23 /* Public */,

 // methods: name, argc, parameters, tag, flags, initial metatype offsets
      14,    0,  125,    2, 0x02,   26 /* Public */,
      15,    0,  126,    2, 0x102,   27 /* Public | MethodIsConst  */,
      16,    5,  127,    2, 0x02,   28 /* Public */,
      22,    1,  138,    2, 0x02,   34 /* Public */,
      22,    0,  141,    2, 0x22,   36 /* Public | MethodCloned */,
      24,    0,  142,    2, 0x02,   37 /* Public */,
      25,    1,  143,    2, 0x102,   38 /* Public | MethodIsConst  */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   10,
    QMetaType::Void, QMetaType::Bool, QMetaType::QString,   12,   13,

 // methods: parameters
    QMetaType::QVariantList,
    QMetaType::QString,
    QMetaType::Bool, QMetaType::QString, QMetaType::QString, QMetaType::QString, QMetaType::QString, QMetaType::QString,   17,   18,   19,   20,   21,
    QMetaType::Bool, QMetaType::QString,   23,
    QMetaType::Bool,
    QMetaType::Void,
    QMetaType::QString, QMetaType::LongLong,   26,

 // properties: name, type, flags
      27, QMetaType::QVariantList, 0x00015001, uint(0), 0,
      28, QMetaType::QString, 0x00015401, uint(-1), 0,
      29, QMetaType::QString, 0x00015401, uint(-1), 0,
      30, QMetaType::Bool, 0x00015401, uint(-1), 0,
      31, QMetaType::Bool, 0x00015103, uint(1), 0,
      32, QMetaType::Bool, 0x00015001, uint(2), 0,
      33, QMetaType::Bool, 0x00015001, uint(3), 0,
      34, QMetaType::QString, 0x00015001, uint(3), 0,
      35, QMetaType::QString, 0x00015001, uint(3), 0,
      36, QMetaType::QString, 0x00015001, uint(4), 0,
      37, QMetaType::QString, 0x00015001, uint(5), 0,
      38, QMetaType::Bool, 0x00015001, uint(6), 0,
      39, QMetaType::QString, 0x00015001, uint(6), 0,

       0        // eod
};

void mat::InstallBackend::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<InstallBackend *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->disksChanged(); break;
        case 1: _t->confirmedChanged(); break;
        case 2: _t->installingChanged(); break;
        case 3: _t->planChanged(); break;
        case 4: _t->installErrorChanged(); break;
        case 5: _t->logChanged(); break;
        case 6: _t->resultChanged(); break;
        case 7: _t->appendLog((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 8: _t->finished((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 9: { QVariantList _r = _t->enumerateDisks();
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 10: { QString _r = _t->detectFirmware();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 11: { bool _r = _t->plan((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[4])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[5])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 12: { bool _r = _t->install((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 13: { bool _r = _t->install();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 14: _t->reboot(); break;
        case 15: { QString _r = _t->formatSize((*reinterpret_cast< std::add_pointer_t<qint64>>(_a[1])));
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (InstallBackend::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::disksChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::confirmedChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::installingChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::planChanged)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::installErrorChanged)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::logChanged)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::resultChanged)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::appendLog)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (InstallBackend::*)(bool , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&InstallBackend::finished)) {
                *result = 8;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<InstallBackend *>(_o);
        (void)_t;
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< QVariantList*>(_v) = _t->disks(); break;
        case 1: *reinterpret_cast< QString*>(_v) = _t->firmware(); break;
        case 2: *reinterpret_cast< QString*>(_v) = _t->sourcePath(); break;
        case 3: *reinterpret_cast< bool*>(_v) = _t->runningAsRoot(); break;
        case 4: *reinterpret_cast< bool*>(_v) = _t->confirmed(); break;
        case 5: *reinterpret_cast< bool*>(_v) = _t->installing(); break;
        case 6: *reinterpret_cast< bool*>(_v) = _t->hasPlan(); break;
        case 7: *reinterpret_cast< QString*>(_v) = _t->planJson(); break;
        case 8: *reinterpret_cast< QString*>(_v) = _t->planError(); break;
        case 9: *reinterpret_cast< QString*>(_v) = _t->installError(); break;
        case 10: *reinterpret_cast< QString*>(_v) = _t->logText(); break;
        case 11: *reinterpret_cast< bool*>(_v) = _t->resultSuccess(); break;
        case 12: *reinterpret_cast< QString*>(_v) = _t->resultMessage(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
        auto *_t = static_cast<InstallBackend *>(_o);
        (void)_t;
        void *_v = _a[0];
        switch (_id) {
        case 4: _t->setConfirmed(*reinterpret_cast< bool*>(_v)); break;
        default: break;
        }
    } else if (_c == QMetaObject::ResetProperty) {
    } else if (_c == QMetaObject::BindableProperty) {
    }
#endif // QT_NO_PROPERTIES
}

const QMetaObject mat::InstallBackend::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_mat__InstallBackend.offsetsAndSize,
    qt_meta_data_mat__InstallBackend,
    qt_static_metacall,
    nullptr,
qt_incomplete_metaTypeArray<qt_meta_stringdata_mat__InstallBackend_t
, QtPrivate::TypeAndForceComplete<QVariantList, std::true_type>, QtPrivate::TypeAndForceComplete<QString, std::true_type>, QtPrivate::TypeAndForceComplete<QString, std::true_type>, QtPrivate::TypeAndForceComplete<bool, std::true_type>, QtPrivate::TypeAndForceComplete<bool, std::true_type>, QtPrivate::TypeAndForceComplete<bool, std::true_type>, QtPrivate::TypeAndForceComplete<bool, std::true_type>, QtPrivate::TypeAndForceComplete<QString, std::true_type>, QtPrivate::TypeAndForceComplete<QString, std::true_type>, QtPrivate::TypeAndForceComplete<QString, std::true_type>, QtPrivate::TypeAndForceComplete<QString, std::true_type>, QtPrivate::TypeAndForceComplete<bool, std::true_type>, QtPrivate::TypeAndForceComplete<QString, std::true_type>, QtPrivate::TypeAndForceComplete<InstallBackend, std::true_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<bool, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>

, QtPrivate::TypeAndForceComplete<QVariantList, std::false_type>, QtPrivate::TypeAndForceComplete<QString, std::false_type>, QtPrivate::TypeAndForceComplete<bool, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>, QtPrivate::TypeAndForceComplete<bool, std::false_type>, QtPrivate::TypeAndForceComplete<const QString &, std::false_type>, QtPrivate::TypeAndForceComplete<bool, std::false_type>, QtPrivate::TypeAndForceComplete<void, std::false_type>, QtPrivate::TypeAndForceComplete<QString, std::false_type>, QtPrivate::TypeAndForceComplete<qint64, std::false_type>

>,
    nullptr
} };


const QMetaObject *mat::InstallBackend::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *mat::InstallBackend::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_mat__InstallBackend.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int mat::InstallBackend::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 16)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 16;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 13;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void mat::InstallBackend::disksChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void mat::InstallBackend::confirmedChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void mat::InstallBackend::installingChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void mat::InstallBackend::planChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void mat::InstallBackend::installErrorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void mat::InstallBackend::logChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void mat::InstallBackend::resultChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void mat::InstallBackend::appendLog(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void mat::InstallBackend::finished(bool _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
