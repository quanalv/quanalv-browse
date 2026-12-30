#include "PasswordStore.h"

#include <QClipboard>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMessageBox>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>
#include <QVBoxLayout>
#include <QVariantMap>
#include <QWebEnginePage>
#include <QWebEngineScript>
#include <QWebEngineView>

namespace {

class PasswordsWebPage : public QWebEnginePage {
public:
    PasswordsWebPage(QWebEngineProfile *profile,
                     PasswordStore *store,
                     QWidget *dialogParent,
                     std::function<void()> onRefresh,
                     QObject *parent = nullptr)
        : QWebEnginePage(profile, parent),
          m_store(store),
          m_dialogParent(dialogParent),
          m_onRefresh(std::move(onRefresh)) {}

protected:
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override {
        if (m_store && url.scheme() == QLatin1String("qbrowse") &&
            url.host() == QLatin1String("passwords")) {
            const QString path = url.path();
            const QUrlQuery q(url);
            const qint64 id = q.queryItemValue(QStringLiteral("id")).toLongLong();

            if (path == QLatin1String("/add")) {
                QMetaObject::invokeMethod(m_store, [store = m_store, parent = m_dialogParent, refresh = m_onRefresh]() {
                    if (!store) {
                        return;
                    }
                    // Open Add Login dialog safely outside navigation callback
                    if (store->isIncognito()) {
                        QMessageBox::information(
                            parent,
                            QStringLiteral("Private Window"),
                            QStringLiteral("Saving passwords is disabled in Private windows.")
                        );
                        return;
                    }
                    QDialog dialog(parent);
                    dialog.setModal(true);
                    dialog.setWindowTitle(QStringLiteral("Add Login - Quanalv Browse"));
                    dialog.setMinimumWidth(380);
                    dialog.setStyleSheet(QStringLiteral(
                        "QDialog { background: #FFFFFF; color: #0F172A; }"
                        "QLabel { color: #0F172A; background: transparent; font-size: 13px; }"
                        "QLabel#heading { color: #0B192C; font-size: 16px; font-weight: 700; }"
                        "QLineEdit { background: #FFFFFF; color: #0F172A; border: 1px solid #94A3B8; "
                        "  border-radius: 0px; padding: 6px 8px; font-size: 13px; min-width: 240px; }"
                        "QLineEdit:focus { border-color: #102542; }"
                        "QPushButton { background: #FFFFFF; color: #0B192C; border: 1px solid #CBD5E1; "
                        "  border-radius: 0px; padding: 6px 14px; font-size: 13px; font-weight: 600; }"
                        "QPushButton:hover { background: #F1F5F9; }"
                        "QPushButton#primary { background: #102542; color: #FFFFFF; border-color: #0B192C; }"
                        "QPushButton#primary:hover { background: #1E3A5F; }"
                    ));

                    auto *root = new QVBoxLayout(&dialog);
                    root->setContentsMargins(20, 18, 20, 18);
                    root->setSpacing(12);

                    auto *heading = new QLabel(QStringLiteral("Add saved login"), &dialog);
                    heading->setObjectName(QStringLiteral("heading"));

                    auto *form = new QFormLayout();
                    form->setSpacing(8);
                    auto *siteEdit = new QLineEdit(&dialog);
                    siteEdit->setPlaceholderText(QStringLiteral("https://example.com"));
                    auto *userEdit = new QLineEdit(&dialog);
                    userEdit->setPlaceholderText(QStringLiteral("username or email"));
                    auto *passEdit = new QLineEdit(&dialog);
                    passEdit->setPlaceholderText(QStringLiteral("password"));
                    passEdit->setEchoMode(QLineEdit::Password);

                    form->addRow(QStringLiteral("Site:"), siteEdit);
                    form->addRow(QStringLiteral("Username:"), userEdit);
                    form->addRow(QStringLiteral("Password:"), passEdit);

                    auto *btns = new QHBoxLayout();
                    btns->addStretch(1);
                    auto *cancelBtn = new QPushButton(QStringLiteral("Cancel"), &dialog);
                    auto *saveBtn = new QPushButton(QStringLiteral("Save"), &dialog);
                    saveBtn->setObjectName(QStringLiteral("primary"));
                    saveBtn->setDefault(true);
                    btns->addWidget(cancelBtn);
                    btns->addWidget(saveBtn);

                    root->addWidget(heading);
                    root->addLayout(form);
                    root->addLayout(btns);

                    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
                    QObject::connect(saveBtn, &QPushButton::clicked, &dialog, &QDialog::accept);

                    if (dialog.exec() == QDialog::Accepted) {
                        if (store->saveCredential(siteEdit->text(), userEdit->text(), passEdit->text())) {
                            if (refresh) {
                                refresh();
                            }
                        }
                    }
                }, Qt::QueuedConnection);
                return false;
            }

            if (path == QLatin1String("/copy-user")) {
                for (const PasswordEntry &entry : m_store->listEntries()) {
                    if (entry.id == id) {
                        if (QClipboard *cb = QGuiApplication::clipboard()) {
                            cb->setText(entry.username);
                        }
                        break;
                    }
                }
                return false;
            }

            if (path == QLatin1String("/copy-pass")) {
                const QString secret = m_store->revealPassword(id);
                if (!secret.isEmpty()) {
                    if (QClipboard *cb = QGuiApplication::clipboard()) {
                        cb->setText(secret);
                    }
                }
                return false;
            }

            if (path == QLatin1String("/delete")) {
                m_store->removeEntry(id);
                if (m_onRefresh) {
                    m_onRefresh();
                }
                return false;
            }

            if (path == QLatin1String("/clear")) {
                QMetaObject::invokeMethod(m_store, [store = m_store, parent = m_dialogParent, refresh = m_onRefresh]() {
                    if (!store) {
                        return;
                    }
                    const auto choice = QMessageBox::question(
                        parent,
                        QStringLiteral("Clear Saved Passwords"),
                        QStringLiteral("Permanently remove all saved logins from this device?"),
                        QMessageBox::Yes | QMessageBox::No,
                        QMessageBox::No
                    );
                    if (choice == QMessageBox::Yes) {
                        store->clearAll();
                        if (refresh) {
                            refresh();
                        }
                    }
                }, Qt::QueuedConnection);
                return false;
            }
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    QPointer<PasswordStore> m_store;
    QPointer<QWidget> m_dialogParent;
    std::function<void()> m_onRefresh;
};

QIcon keyActionIcon() {
    QPixmap px(18, 18);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);

    QLinearGradient plate(1, 1, 1, 17);
    plate.setColorAt(0.0, QColor("#F5F8FC"));
    plate.setColorAt(0.55, QColor("#D5E1EE"));
    plate.setColorAt(1.0, QColor("#AEC1D6"));
    p.setBrush(plate);
    p.setPen(QPen(QColor("#3E546E"), 1.0));
    p.drawRect(QRectF(1.5, 1.5, 15, 15));

    p.setPen(QPen(QColor("#FFFFFF"), 0.8));
    p.drawLine(QPointF(2.5, 2.5), QPointF(15.5, 2.5));

    // Key ring + blade
    p.setBrush(QColor("#F7DF7C"));
    p.setPen(QPen(QColor("#6E4F08"), 1.2));
    p.drawEllipse(QRectF(4.0, 6.2, 5.2, 5.2));
    p.drawLine(QPointF(9.2, 8.8), QPointF(14.2, 8.8));
    p.drawLine(QPointF(12.2, 8.8), QPointF(12.2, 11.4));
    p.drawLine(QPointF(14.0, 8.8), QPointF(14.0, 10.9));

    return QIcon(px);
}

} // namespace

PasswordStore::PasswordStore(bool incognito, QObject *parent)
    : QObject(parent),
      m_incognito(incognito),
      m_connectionName("quanalv_passwords_" + QUuid::createUuid().toString()) {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);

    m_key = loadOrCreateKey(dataDir);

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(QDir(dataDir).filePath(QStringLiteral("passwords.db")));

    if (m_db.open()) {
        QSqlQuery query(m_db);
        query.exec(
            "CREATE TABLE IF NOT EXISTS passwords ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  origin TEXT NOT NULL,"
            "  username TEXT NOT NULL,"
            "  password_enc TEXT NOT NULL,"
            "  created_at INTEGER NOT NULL DEFAULT (strftime('%s','now'))"
            ")"
        );
    }
}

PasswordStore::~PasswordStore() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

QByteArray PasswordStore::loadOrCreateKey(const QString &dataDir) {
    const QString keyPath = QDir(dataDir).filePath(QStringLiteral("passwords.key"));
    QFile file(keyPath);
    if (file.exists() && file.open(QIODevice::ReadOnly)) {
        const QByteArray raw = QByteArray::fromBase64(file.readAll().trimmed());
        if (raw.size() == 32) {
            return raw;
        }
    }

    QByteArray newKey(32, '\0');
    auto *rng = QRandomGenerator::system();
    for (int i = 0; i < 32; i += 4) {
        const quint32 r = rng->generate();
        newKey[i] = static_cast<char>((r >> 24) & 0xFF);
        newKey[i + 1] = static_cast<char>((r >> 16) & 0xFF);
        newKey[i + 2] = static_cast<char>((r >> 8) & 0xFF);
        newKey[i + 3] = static_cast<char>(r & 0xFF);
    }

    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(newKey.toBase64());
        file.close();
        file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }
    return newKey;
}

QByteArray PasswordStore::keystream(const QByteArray &key, const QByteArray &nonce, int length) {
    QByteArray out;
    out.reserve(length);
    quint32 counter = 0;
    while (out.size() < length) {
        QCryptographicHash h(QCryptographicHash::Sha256);
        h.addData(key);
        h.addData(nonce);
        char ctr[4] = {
            static_cast<char>((counter >> 24) & 0xFF),
            static_cast<char>((counter >> 16) & 0xFF),
            static_cast<char>((counter >> 8) & 0xFF),
            static_cast<char>(counter & 0xFF)
        };
        h.addData(QByteArrayView(ctr, 4));
        out.append(h.result());
        ++counter;
    }
    out.truncate(length);
    return out;
}

QByteArray PasswordStore::computeTag(const QByteArray &key,
                                     const QByteArray &nonce,
                                     const QByteArray &cipher) {
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(QByteArrayLiteral("quanalv-pw-mac-v1:"));
    h.addData(key);
    h.addData(nonce);
    h.addData(cipher);
    return h.result();
}

QByteArray PasswordStore::encryptSecret(const QString &plainText) const {
    const QByteArray plain = plainText.toUtf8();
    QByteArray nonce(16, '\0');
    auto *rng = QRandomGenerator::system();
    for (int i = 0; i < 16; i += 4) {
        const quint32 r = rng->generate();
        nonce[i] = static_cast<char>((r >> 24) & 0xFF);
        nonce[i + 1] = static_cast<char>((r >> 16) & 0xFF);
        nonce[i + 2] = static_cast<char>((r >> 8) & 0xFF);
        nonce[i + 3] = static_cast<char>(r & 0xFF);
    }

    const QByteArray stream = keystream(m_key, nonce, plain.size());
    QByteArray cipher(plain.size(), '\0');
    for (int i = 0; i < plain.size(); ++i) {
        cipher[i] = static_cast<char>(plain[i] ^ stream[i]);
    }
    const QByteArray tag = computeTag(m_key, nonce, cipher);

    QByteArray combined;
    combined.reserve(nonce.size() + cipher.size() + tag.size());
    combined.append(nonce);
    combined.append(cipher);
    combined.append(tag);
    return combined.toBase64();
}

QString PasswordStore::decryptSecret(const QByteArray &blob, bool *ok) const {
    if (ok) {
        *ok = false;
    }
    const QByteArray raw = QByteArray::fromBase64(blob);
    if (raw.size() < 16 + 32) {
        return {};
    }
    const QByteArray nonce = raw.left(16);
    const QByteArray tag = raw.right(32);
    const QByteArray cipher = raw.mid(16, raw.size() - 48);

    const QByteArray expectedTag = computeTag(m_key, nonce, cipher);
    if (expectedTag != tag) {
        return {};
    }

    const QByteArray stream = keystream(m_key, nonce, cipher.size());
    QByteArray plain(cipher.size(), '\0');
    for (int i = 0; i < cipher.size(); ++i) {
        plain[i] = static_cast<char>(cipher[i] ^ stream[i]);
    }
    if (ok) {
        *ok = true;
    }
    return QString::fromUtf8(plain);
}

QString PasswordStore::normalizeOrigin(const QString &raw) {
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    const QUrl parsed = trimmed.contains(QStringLiteral("://"))
        ? QUrl(trimmed)
        : QUrl(QStringLiteral("https://") + trimmed);
    if (!parsed.host().isEmpty()) {
        return parsed.host().toLower();
    }
    return trimmed;
}

bool PasswordStore::hasExactCredential(const QString &origin,
                                       const QString &username,
                                       const QString &password) const {
    if (!m_db.isOpen()) {
        return false;
    }
    const QString cleanOrigin = normalizeOrigin(origin);
    const QString cleanUser = username.trimmed();
    if (cleanOrigin.isEmpty() || cleanUser.isEmpty()) {
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare("SELECT password_enc FROM passwords WHERE origin = ? AND username = ?");
    query.addBindValue(cleanOrigin);
    query.addBindValue(cleanUser);
    if (query.exec()) {
        while (query.next()) {
            bool ok = false;
            const QString saved = decryptSecret(query.value(0).toString().toLatin1(), &ok);
            if (ok && saved == password) {
                return true;
            }
        }
    }
    return false;
}

bool PasswordStore::saveCredential(const QString &origin,
                                   const QString &username,
                                   const QString &password) {
    if (m_incognito || !m_db.isOpen()) {
        return false;
    }
    const QString cleanOrigin = normalizeOrigin(origin);
    const QString cleanUser = username.trimmed();
    if (cleanOrigin.isEmpty() || cleanUser.isEmpty() || password.isEmpty()) {
        return false;
    }

    const QString encrypted = QString::fromLatin1(encryptSecret(password));
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO passwords (origin, username, password_enc) VALUES (?, ?, ?)"
    );
    query.addBindValue(cleanOrigin);
    query.addBindValue(cleanUser);
    query.addBindValue(encrypted);
    if (!query.exec()) {
        return false;
    }
    emit passwordsChanged();
    return true;
}

QVector<PasswordEntry> PasswordStore::listEntries() const {
    QVector<PasswordEntry> out;
    if (!m_db.isOpen()) {
        return out;
    }
    QSqlQuery query(m_db);
    if (query.exec("SELECT id, origin, username FROM passwords ORDER BY id DESC")) {
        while (query.next()) {
            PasswordEntry entry;
            entry.id = query.value(0).toLongLong();
            entry.origin = query.value(1).toString();
            entry.username = query.value(2).toString();
            out.push_back(entry);
        }
    }
    return out;
}

QString PasswordStore::revealPassword(qint64 id) const {
    if (!m_db.isOpen() || id <= 0) {
        return {};
    }
    QSqlQuery query(m_db);
    query.prepare("SELECT password_enc FROM passwords WHERE id = ?");
    query.addBindValue(id);
    if (query.exec() && query.next()) {
        return decryptSecret(query.value(0).toString().toLatin1());
    }
    return {};
}

bool PasswordStore::removeEntry(qint64 id) {
    if (!m_db.isOpen() || id <= 0) {
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM passwords WHERE id = ?");
    query.addBindValue(id);
    if (!query.exec()) {
        return false;
    }
    emit passwordsChanged();
    return true;
}

void PasswordStore::clearAll() {
    if (!m_db.isOpen()) {
        return;
    }
    QSqlQuery query(m_db);
    query.exec("DELETE FROM passwords");
    emit passwordsChanged();
}

namespace {

class LoginTriggerFilter : public QObject {
public:
    LoginTriggerFilter(std::function<void()> onTrigger, QObject *parent = nullptr)
        : QObject(parent), m_onTrigger(std::move(onTrigger)) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::KeyPress) {
            auto *ke = static_cast<QKeyEvent *>(event);
            if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
                if (m_onTrigger) {
                    m_onTrigger();
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            if (m_onTrigger) {
                m_onTrigger();
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    std::function<void()> m_onTrigger;
};

} // namespace

void PasswordStore::attachView(QWebEngineView *view, QWidget *promptHost) {
    if (m_incognito || !view || !view->page()) {
        return;
    }

    QPointer<QWebEngineView> safeView(view);
    QPointer<QWidget> safeHost(promptHost);

    auto probe = [this, safeView, safeHost]() {
        if (safeView && safeHost) {
            probePendingLogin(safeView, safeHost);
        }
    };

    connect(view, &QWebEngineView::loadFinished, this, [this, safeView](bool ok) {
        if (ok && safeView) {
            installFormObserver(safeView);
        }
    });

    connect(view, &QWebEngineView::loadStarted, this, probe);

    auto *filter = new LoginTriggerFilter(probe, view);
    view->installEventFilter(filter);
    if (QWidget *proxy = view->focusProxy()) {
        proxy->installEventFilter(filter);
    }
    connect(view, &QWebEngineView::loadFinished, view, [safeView, filter](bool) {
        if (safeView && safeView->focusProxy()) {
            safeView->focusProxy()->removeEventFilter(filter);
            safeView->focusProxy()->installEventFilter(filter);
        }
    });
}

void PasswordStore::installFormObserver(QWebEngineView *view) {
    if (!view || !view->page()) {
        return;
    }
    const QString scheme = view->url().scheme().toLower();
    if (scheme != QLatin1String("http") && scheme != QLatin1String("https")) {
        return;
    }

    static const QString kObserverJs = QStringLiteral(R"JS(
        (function() {
            if (window.__quanalvPwHooked) return;
            window.__quanalvPwHooked = true;
            let state = { user: '', pass: '', submitted: false };

            function findUsername(scope) {
                const selectors = [
                    'input[type="email"]',
                    'input[autocomplete="username"]',
                    'input[name*="user" i]',
                    'input[name*="email" i]',
                    'input[name*="login" i]',
                    'input[id*="user" i]',
                    'input[id*="email" i]',
                    'input[type="text"]'
                ];
                for (const sel of selectors) {
                    const list = scope.querySelectorAll(sel);
                    for (const el of list) {
                        if (el && el.value && el.value.trim().length > 0 && el.offsetParent !== null) {
                            return el.value.trim();
                        }
                    }
                }
                return '';
            }

            function captureFromScope(scope, markSubmitted) {
                const pwInputs = scope.querySelectorAll('input[type="password"]');
                let passVal = '';
                for (const pw of pwInputs) {
                    if (pw && pw.value && pw.value.length > 0) {
                        passVal = pw.value;
                        break;
                    }
                }
                if (!passVal) return;
                const userVal = findUsername(scope) || findUsername(document);
                if (userVal) {
                    state.user = userVal;
                    state.pass = passVal;
                    if (markSubmitted) {
                        state.submitted = true;
                    }
                }
            }

            document.addEventListener('submit', function(e) {
                const form = e.target && e.target.querySelectorAll ? e.target : document;
                captureFromScope(form, true);
            }, true);

            document.addEventListener('click', function(e) {
                const btn = e.target && e.target.closest
                    ? e.target.closest('button, input[type="submit"], [role="button"]')
                    : null;
                if (btn) {
                    const form = btn.form || document;
                    captureFromScope(form, true);
                }
            }, true);

            document.addEventListener('keydown', function(e) {
                if (e.key === 'Enter' && e.target && e.target.tagName === 'INPUT') {
                    const form = e.target.form || document;
                    captureFromScope(form, true);
                }
            }, true);

            window.__quanalvConsumeLogin = function() {
                if (!state.submitted || !state.user || !state.pass) {
                    return null;
                }
                const out = {
                    origin: window.location.origin || window.location.hostname || '',
                    username: state.user,
                    password: state.pass
                };
                state = { user: '', pass: '', submitted: false };
                return out;
            };
        })();
    )JS");

    view->page()->runJavaScript(kObserverJs, QWebEngineScript::ApplicationWorld);
}

void PasswordStore::probePendingLogin(QWebEngineView *view, QWidget *promptHost) {
    if (m_incognito || !view || !view->page() || !promptHost) {
        return;
    }
    const QString scheme = view->url().scheme().toLower();
    if (scheme != QLatin1String("http") && scheme != QLatin1String("https")) {
        return;
    }

    QPointer<QWidget> safeHost(promptHost);
    const QString fallbackOrigin = view->url().host();
    view->page()->runJavaScript(
        QStringLiteral("window.__quanalvConsumeLogin ? window.__quanalvConsumeLogin() : null;"),
        QWebEngineScript::ApplicationWorld,
        [this, safeHost, fallbackOrigin](const QVariant &res) {
            if (!safeHost || !res.isValid() || res.isNull()) {
                return;
            }
            const QVariantMap map = res.toMap();
            const QString origin = map.value(QStringLiteral("origin")).toString().trimmed().isEmpty()
                ? fallbackOrigin
                : map.value(QStringLiteral("origin")).toString();
            const QString username = map.value(QStringLiteral("username")).toString().trimmed();
            const QString password = map.value(QStringLiteral("password")).toString();
            if (origin.isEmpty() || username.isEmpty() || password.isEmpty()) {
                return;
            }
            if (hasExactCredential(origin, username, password)) {
                return;
            }
            showSavePrompt(safeHost, origin, username, password);
        }
    );
}

void PasswordStore::showSavePrompt(QWidget *promptHost,
                                   const QString &origin,
                                   const QString &username,
                                   const QString &password) {
    if (m_incognito || !promptHost) {
        return;
    }

    auto *hostLayout = qobject_cast<QVBoxLayout *>(promptHost->layout());
    if (!hostLayout) {
        return;
    }

    if (m_activePromptBar) {
        hostLayout->removeWidget(m_activePromptBar);
        m_activePromptBar->deleteLater();
        m_activePromptBar = nullptr;
    }

    auto *bar = new QWidget(promptHost);
    bar->setObjectName(QStringLiteral("SavePasswordBar"));
    bar->setStyleSheet(QStringLiteral(
        "QWidget#SavePasswordBar { background: #F8FAFC; border-top: 1px solid #CBD5E1; }"
        "QLabel { color: #0B192C; font-size: 13px; font-weight: 600; background: transparent; }"
        "QPushButton { background: #FFFFFF; color: #0B192C; border: 1px solid #94A3B8; "
        "  border-radius: 0px; padding: 5px 14px; font-size: 12px; font-weight: 600; }"
        "QPushButton:hover { background: #E2E8F0; }"
        "QPushButton#saveBtn { background: #102542; color: #FFFFFF; border: 1px solid #0B192C; }"
        "QPushButton#saveBtn:hover { background: #1E3A5F; }"
    ));

    auto *row = new QHBoxLayout(bar);
    row->setContentsMargins(12, 7, 12, 7);
    row->setSpacing(8);

    const QString cleanOrigin = normalizeOrigin(origin);
    auto *label = new QLabel(
        QStringLiteral("Save password for %1 (%2)?").arg(cleanOrigin, username),
        bar
    );

    auto *notNowBtn = new QPushButton(QStringLiteral("Not now"), bar);
    auto *saveBtn = new QPushButton(QStringLiteral("Save"), bar);
    saveBtn->setObjectName(QStringLiteral("saveBtn"));

    row->addWidget(label);
    row->addStretch(1);
    row->addWidget(notNowBtn);
    row->addWidget(saveBtn);

    hostLayout->addWidget(bar);
    m_activePromptBar = bar;

    auto dismiss = [this, bar, promptHost]() {
        if (auto *l = qobject_cast<QVBoxLayout *>(promptHost->layout())) {
            l->removeWidget(bar);
        }
        if (m_activePromptBar == bar) {
            m_activePromptBar = nullptr;
        }
        bar->deleteLater();
    };

    connect(saveBtn, &QPushButton::clicked, bar, [this, cleanOrigin, username, password, dismiss]() {
        saveCredential(cleanOrigin, username, password);
        dismiss();
    });
    connect(notNowBtn, &QPushButton::clicked, bar, dismiss);
}

QWebEnginePage *PasswordStore::createManagementPage(QWebEngineProfile *profile,
                                                    QWidget *dialogParent,
                                                    std::function<void()> onRefresh,
                                                    QObject *parent) {
    return new PasswordsWebPage(profile, this, dialogParent, std::move(onRefresh), parent);
}

QToolButton *PasswordStore::createToolbarButton(QWidget *parent,
                                                std::function<void()> onOpen) const {
    auto *btn = new QToolButton(parent);
    btn->setText(QStringLiteral("Passwords"));
    btn->setToolTip(QStringLiteral("Saved Passwords (qbrowse://passwords)"));
    btn->setIconSize(QSize(16, 16));
    btn->setIcon(keyActionIcon());
    QObject::connect(btn, &QToolButton::clicked, btn, [onOpen = std::move(onOpen)]() {
        if (onOpen) {
            onOpen();
        }
    });
    return btn;
}

QString PasswordStore::renderPageHtml() const {
    const auto entries = listEntries();
    QString rows;
    if (entries.isEmpty()) {
        rows = QStringLiteral(
            "<div class='empty'>No saved logins yet. Click <b>Add login</b> in the sidebar to store encrypted credentials locally.</div>"
        );
    } else {
        for (const PasswordEntry &entry : entries) {
            const QString safeOrigin = entry.origin.toHtmlEscaped();
            const QString safeUser = entry.username.toHtmlEscaped();
            const QString badge = entry.origin.left(1).toUpper().toHtmlEscaped();
            rows += QStringLiteral(
                "<div class='row' data-search='%1 %2'>"
                "  <span class='badge'>%3</span>"
                "  <div class='meta'>"
                "    <div class='title'>%1</div>"
                "    <div class='sub'>%2 · ••••••••</div>"
                "  </div>"
                "  <div class='actions'>"
                "    <a class='action' href='qbrowse://passwords/copy-user?id=%4'>Copy user</a>"
                "    <a class='action' href='qbrowse://passwords/copy-pass?id=%4'>Copy password</a>"
                "    <a class='action action-danger' href='qbrowse://passwords/delete?id=%4'>Delete</a>"
                "  </div>"
                "</div>"
            ).arg(safeOrigin, safeUser, badge).arg(entry.id);
        }
    }

    const QString privateBanner = m_incognito
        ? QStringLiteral("<div class='notice'>Private window: saving new passwords is disabled.</div>")
        : QString();

    return QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<title>Passwords</title>"
        "<style>"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "html, body { margin: 0; padding: 0; width: 100%; height: 100%; "
        "  background: #F5F7FB; color: #0F172A; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
        ".app { display: flex; flex-direction: column; width: 100%; min-height: 100vh; }"
        ".topbar { position: sticky; top: 0; z-index: 10; display: flex; align-items: center; "
        "  height: 58px; background: #FFFFFF; border-bottom: 1px solid #D8E0EA; }"
        ".brand { width: 248px; flex-shrink: 0; padding: 0 22px; "
        "  font-size: 18px; font-weight: 700; color: #0B192C; }"
        ".search-wrap { flex: 1; padding: 0 24px; display: flex; align-items: center; }"
        "#filter { width: 100%; max-width: 680px; height: 36px; padding: 0 12px; "
        "  background: #F1F5F9; border: 1px solid #CBD5E1; color: #0F172A; font-size: 13px; outline: none; }"
        "#filter:focus { background: #FFFFFF; border-color: #102542; }"
        ".body { display: flex; flex: 1; width: 100%; }"
        ".sidebar { width: 248px; flex-shrink: 0; background: #FFFFFF; "
        "  border-right: 1px solid #D8E0EA; padding: 12px 0; }"
        ".nav-item { display: block; padding: 11px 22px; text-decoration: none; "
        "  color: #1E293B; font-size: 13px; font-weight: 600; border-left: 3px solid transparent; }"
        ".nav-item:hover { background: #F1F5F9; }"
        ".nav-item.active { background: #EBF3FE; color: #102542; border-left-color: #102542; }"
        ".nav-danger { color: #991B1B; }"
        ".nav-danger:hover { background: #FEF2F2; }"
        ".main { flex: 1; min-width: 0; width: 100%; background: #FFFFFF; }"
        ".notice { padding: 10px 24px; background: #FFFBEB; color: #92400E; "
        "  border-bottom: 1px solid #FDE68A; font-size: 13px; font-weight: 600; }"
        ".list-head { display: flex; justify-content: space-between; align-items: center; "
        "  padding: 12px 24px; background: #F8FAFC; border-bottom: 1px solid #E2E8F0; "
        "  font-size: 12px; font-weight: 600; color: #475569; text-transform: uppercase; letter-spacing: 0.04em; }"
        ".row { display: flex; align-items: center; gap: 14px; padding: 12px 24px; "
        "  border-bottom: 1px solid #EEF2F6; }"
        ".row:hover { background: #F1F5F9; }"
        ".badge { width: 28px; height: 28px; flex-shrink: 0; display: flex; align-items: center; "
        "  justify-content: center; background: #E2E8F0; color: #0B192C; font-size: 12px; font-weight: 700; }"
        ".meta { flex: 1; min-width: 0; }"
        ".title { font-size: 14px; font-weight: 600; color: #0F172A; "
        "  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
        ".sub { font-size: 12px; color: #64748B; margin-top: 2px; }"
        ".actions { display: flex; gap: 8px; flex-shrink: 0; }"
        ".action { padding: 5px 11px; border: 1px solid #CBD5E1; background: #FFFFFF; "
        "  color: #0B192C; text-decoration: none; font-size: 12px; font-weight: 600; }"
        ".action:hover { background: #E2E8F0; border-color: #102542; }"
        ".action-danger { color: #B91C1C; border-color: #FCA5A5; }"
        ".action-danger:hover { background: #FEF2F2; border-color: #B91C1C; }"
        ".empty { padding: 48px 24px; color: #64748B; font-size: 14px; }"
        "</style></head><body>"
        "<div class='app'>"
        "  <header class='topbar'>"
        "    <div class='brand'>Passwords</div>"
        "    <div class='search-wrap'>"
        "      <input id='filter' type='search' placeholder='Search saved logins'>"
        "    </div>"
        "  </header>"
        "  <div class='body'>"
        "    <aside class='sidebar'>"
        "      <nav>"
        "        <a class='nav-item active' href='#all'>Saved logins</a>"
        "        <a class='nav-item' href='qbrowse://passwords/add'>+ Add login</a>"
        "        <a class='nav-item nav-danger' href='qbrowse://passwords/clear'>Clear all passwords</a>"
        "      </nav>"
        "    </aside>"
        "    <main class='main'>"
        "      %1"
        "      <div class='list-head'><span>Encrypted vault (local)</span><span id='count'>%2 login(s)</span></div>"
        "      <div id='rows'>%3</div>"
        "    </main>"
        "  </div>"
        "</div>"
        "<script>"
        "const input = document.getElementById('filter');"
        "const rows = Array.from(document.querySelectorAll('#rows .row'));"
        "const count = document.getElementById('count');"
        "if (input) {"
        "  input.addEventListener('input', () => {"
        "    const q = input.value.trim().toLowerCase();"
        "    let shown = 0;"
        "    for (const r of rows) {"
        "      const match = !q || (r.dataset.search || '').toLowerCase().includes(q);"
        "      r.style.display = match ? 'flex' : 'none';"
        "      if (match) shown++;"
        "    }"
        "    count.textContent = shown + ' login(s)';"
        "  });"
        "}"
        "</script></body></html>"
    ).arg(privateBanner).arg(entries.size()).arg(rows);
}
