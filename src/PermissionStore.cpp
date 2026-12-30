#include "PermissionStore.h"

#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>
#include <QVBoxLayout>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <array>

PermissionStore::PermissionStore(QObject *parent)
    : QObject(parent),
      m_connectionName("quanalv_perms_" + QUuid::createUuid().toString()) {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(dataDir + "/permissions.db");

    if (m_db.open()) {
        QSqlQuery q(m_db);
        q.exec(
            "CREATE TABLE IF NOT EXISTS permissions ("
            "  origin TEXT NOT NULL,"
            "  feature TEXT NOT NULL,"
            "  granted INTEGER NOT NULL,"
            "  PRIMARY KEY (origin, feature)"
            ")"
        );
    }
}

PermissionStore::~PermissionStore() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

QString PermissionStore::normalizeOrigin(const QUrl &origin) {
    return origin.toString(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment);
}

QString PermissionStore::featureKey(QWebEnginePermission::PermissionType type) {
    switch (type) {
    case QWebEnginePermission::PermissionType::Notifications: return "notifications";
    case QWebEnginePermission::PermissionType::Geolocation: return "geolocation";
    case QWebEnginePermission::PermissionType::MediaAudioCapture: return "mic";
    case QWebEnginePermission::PermissionType::MediaVideoCapture: return "camera";
    case QWebEnginePermission::PermissionType::MediaAudioVideoCapture: return "camera_mic";
    default: return QString();
    }
}

QString PermissionStore::featureLabel(QWebEnginePermission::PermissionType type) {
    switch (type) {
    case QWebEnginePermission::PermissionType::Notifications: return "Notifications";
    case QWebEnginePermission::PermissionType::Geolocation: return "Location";
    case QWebEnginePermission::PermissionType::MediaAudioCapture: return "Microphone";
    case QWebEnginePermission::PermissionType::MediaVideoCapture: return "Camera";
    case QWebEnginePermission::PermissionType::MediaAudioVideoCapture: return "Camera and Microphone";
    default: return "Site feature";
    }
}

bool PermissionStore::lookup(const QUrl &origin,
                             QWebEnginePermission::PermissionType type,
                             bool *outGranted) const {
    const QString key = featureKey(type);
    if (!m_db.isOpen() || key.isEmpty() || origin.host().isEmpty()) {
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare("SELECT granted FROM permissions WHERE origin = ? AND feature = ? LIMIT 1");
    q.addBindValue(normalizeOrigin(origin));
    q.addBindValue(key);
    if (q.exec() && q.next()) {
        if (outGranted) {
            *outGranted = q.value(0).toInt() != 0;
        }
        return true;
    }
    return false;
}

void PermissionStore::save(const QUrl &origin,
                           QWebEnginePermission::PermissionType type,
                           bool granted) {
    const QString key = featureKey(type);
    if (!m_db.isOpen() || key.isEmpty() || origin.host().isEmpty()) {
        return;
    }
    QSqlQuery q(m_db);
    q.prepare("INSERT OR REPLACE INTO permissions (origin, feature, granted) VALUES (?, ?, ?)");
    q.addBindValue(normalizeOrigin(origin));
    q.addBindValue(key);
    q.addBindValue(granted ? 1 : 0);
    q.exec();
}

QVector<PermissionEntry> PermissionStore::all() const {
    QVector<PermissionEntry> list;
    if (!m_db.isOpen()) {
        return list;
    }
    QSqlQuery q(m_db);
    if (q.exec("SELECT origin, feature, granted FROM permissions ORDER BY origin ASC")) {
        while (q.next()) {
            list.push_back({q.value(0).toString(), q.value(1).toString(), q.value(2).toInt() != 0});
        }
    }
    return list;
}

void PermissionStore::remove(const QString &origin, const QString &feature) {
    if (!m_db.isOpen()) {
        return;
    }
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM permissions WHERE origin = ? AND feature = ?");
    q.addBindValue(origin);
    q.addBindValue(feature);
    q.exec();
}

void PermissionStore::showSitePermissionsDialog(QWidget *parent,
                                                QWebEnginePage *page,
                                                PermissionStore *store) {
    if (!page) {
        return;
    }
    const QUrl url = page->url();
    if (url.host().isEmpty()) {
        return;
    }

    const QString originKey = normalizeOrigin(url);
    const QUrl securityOrigin(originKey);
    QWebEngineProfile *profile = page->profile();

    static constexpr std::array<QWebEnginePermission::PermissionType, 5> kTypes = {
        QWebEnginePermission::PermissionType::Notifications,
        QWebEnginePermission::PermissionType::Geolocation,
        QWebEnginePermission::PermissionType::MediaAudioCapture,
        QWebEnginePermission::PermissionType::MediaVideoCapture,
        QWebEnginePermission::PermissionType::MediaAudioVideoCapture,
    };

    QDialog dialog(parent);
    dialog.setWindowTitle("Site Permissions");
    dialog.setMinimumWidth(420);
    dialog.setStyleSheet(
        "QDialog { background: #FFFFFF; }"
        "QLabel { color: #0F172A; background: transparent; }"
        "QComboBox { background: #FFFFFF; color: #0F172A; border: 1px solid #CBD5E1; "
        "  border-radius: 0px; padding: 4px 8px; min-width: 130px; }"
        "QComboBox QAbstractItemView { background: #FFFFFF; color: #0F172A; "
        "  selection-background-color: #102542; selection-color: #FFFFFF; }"
        "QPushButton { background: #FFFFFF; color: #0F172A; border: 1px solid #CBD5E1; "
        "  border-radius: 0px; padding: 6px 14px; font-weight: 600; }"
        "QPushButton:hover { background: #F1F5F9; border-color: #102542; }"
    );

    auto *root = new QVBoxLayout(&dialog);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel(QString("Permissions for %1").arg(originKey), &dialog);
    title->setStyleSheet("color: #0B192C; background: transparent; font-size: 14px; font-weight: 700;");
    root->addWidget(title);

    auto *subtitle = new QLabel("Changes apply only to this site.", &dialog);
    subtitle->setStyleSheet("color: #475569; background: transparent; font-size: 12px;");
    root->addWidget(subtitle);

    auto *grid = new QGridLayout();
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);

    std::array<QComboBox *, 5> combos{};
    for (size_t i = 0; i < kTypes.size(); ++i) {
        const auto type = kTypes[i];
        auto *lbl = new QLabel(featureLabel(type), &dialog);
        lbl->setStyleSheet("color: #0F172A; background: transparent; font-size: 13px; font-weight: 500;");

        auto *combo = new QComboBox(&dialog);
        combo->addItem("Ask (default)", 0);
        combo->addItem("Allow", 1);
        combo->addItem("Block", 2);

        bool granted = false;
        if (store && store->lookup(securityOrigin, type, &granted)) {
            combo->setCurrentIndex(granted ? 1 : 2);
        } else if (profile) {
            const QWebEnginePermission perm = profile->queryPermission(securityOrigin, type);
            if (perm.isValid()) {
                if (perm.state() == QWebEnginePermission::State::Granted) {
                    combo->setCurrentIndex(1);
                } else if (perm.state() == QWebEnginePermission::State::Denied) {
                    combo->setCurrentIndex(2);
                }
            }
        }

        combos[i] = combo;
        grid->addWidget(lbl, static_cast<int>(i), 0);
        grid->addWidget(combo, static_cast<int>(i), 1);
    }
    root->addLayout(grid);

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);

    auto *resetBtn = new QPushButton("Reset All", &dialog);
    auto *cancelBtn = new QPushButton("Cancel", &dialog);
    auto *saveBtn = new QPushButton("Save", &dialog);
    saveBtn->setStyleSheet(
        "QPushButton { background: #102542; color: #FFFFFF; border: 1px solid #0B192C; "
        "  border-radius: 0px; padding: 6px 16px; font-weight: 600; }"
        "QPushButton:hover { background: #1E3A5F; }"
    );

    btnRow->addWidget(resetBtn);
    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    root->addLayout(btnRow);

    QObject::connect(resetBtn, &QPushButton::clicked, &dialog, [&combos]() {
        for (QComboBox *c : combos) {
            c->setCurrentIndex(0);
        }
    });
    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(saveBtn, &QPushButton::clicked, &dialog, &QDialog::accept);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    for (size_t i = 0; i < kTypes.size(); ++i) {
        const auto type = kTypes[i];
        const int choice = combos[i]->currentData().toInt();
        const QWebEnginePermission perm =
            profile ? profile->queryPermission(securityOrigin, type) : QWebEnginePermission();

        if (choice == 0) {
            if (store) {
                store->remove(originKey, featureKey(type));
            }
            if (perm.isValid()) {
                perm.reset();
            }
        } else if (choice == 1) {
            if (store) {
                store->save(securityOrigin, type, true);
            }
            if (perm.isValid()) {
                perm.grant();
            }
        } else if (choice == 2) {
            if (store) {
                store->save(securityOrigin, type, false);
            }
            if (perm.isValid()) {
                perm.deny();
            }
        }
    }
}