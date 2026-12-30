#include "ProfileManager.h"

#include <QButtonGroup>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStandardPaths>
#include <QUuid>
#include <QVBoxLayout>
#include <array>
#include <functional>

namespace {

BrowserProfile g_activeProfile = {"personal", "Personal", "#102542"};

struct SwatchColor {
    const char *label;
    const char *hex;
};

static constexpr std::array<SwatchColor, 6> kSwatches = {{
    {"Deep Navy", "#102542"},
    {"Ocean Blue", "#2563EB"},
    {"Teal", "#0F766E"},
    {"Indigo", "#4F46E5"},
    {"Amber", "#B45309"},
    {"Crimson", "#BE123C"},
}};

QString baseAppDataDir() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    return dir;
}

QString profilesFilePath() {
    return baseAppDataDir() + "/profiles.json";
}

QString sanitizeProfileId(const QString &name) {
    QString id = name.trimmed().toLower();
    id.replace(QRegularExpression("[^a-z0-9]+"), "-");
    id.remove(QRegularExpression("^-+|-+$"));
    if (id.isEmpty()) {
        id = "user";
    }
    return id.left(24) + "-" + QUuid::createUuid().toString(QUuid::Id128).left(6);
}

QPixmap makeBrandMark() {
    QPixmap px(36, 36);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(0, 0, 36, 36, QColor("#1E3A5F"));
    p.setPen(QPen(QColor("#5C8EC4"), 1.5));
    p.drawRect(1, 1, 34, 34);
    p.setPen(QPen(QColor("#FFFFFF"), 2.4));
    p.drawEllipse(QRectF(9, 8, 18, 18));
    p.drawLine(QPointF(21, 21), QPointF(28, 28));
    return px;
}

class ClickableCard : public QFrame {
public:
    explicit ClickableCard(std::function<void()> onClick, QWidget *parent = nullptr)
        : QFrame(parent), m_onClick(std::move(onClick)) {
        setCursor(Qt::PointingHandCursor);
    }

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton && m_onClick) {
            m_onClick();
            return;
        }
        QFrame::mouseDoubleClickEvent(event);
    }

private:
    std::function<void()> m_onClick;
};

class ProfilePickerDialog : public QDialog {
public:
    explicit ProfilePickerDialog(QWidget *parent = nullptr) : QDialog(parent) {
        setWindowTitle("Quanalv Browse — Profiles");
        setMinimumSize(760, 520);
        resize(820, 560);
        setStyleSheet(
            "QDialog { background: #F1F5F9; }"
            "QLabel { color: #0F172A; background: transparent; }"
            "QScrollArea { background: transparent; border: none; }"
            "QScrollBar:vertical { background: #E2E8F0; width: 8px; border: none; }"
            "QScrollBar::handle:vertical { background: #94A3B8; min-height: 24px; }"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
            "QLineEdit { background: #F8FAFC; color: #0F172A; border: 1px solid #CBD5E1; "
            "  border-radius: 0px; padding: 0 12px; font-size: 13px; height: 36px; }"
            "QLineEdit:focus { background: #FFFFFF; border: 1px solid #102542; }"
        );

        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        // Signature Deep Navy hero header bar
        auto *header = new QWidget(this);
        header->setFixedHeight(80);
        header->setStyleSheet(
            "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
            "  stop:0 #0B192C, stop:0.65 #102542, stop:1 #162E4D); "
            "border-bottom: 2px solid #2A4D7A;"
        );
        auto *headerLayout = new QHBoxLayout(header);
        headerLayout->setContentsMargins(28, 16, 28, 16);
        headerLayout->setSpacing(14);

        auto *logo = new QLabel(header);
        logo->setPixmap(makeBrandMark());
        logo->setFixedSize(36, 36);
        logo->setStyleSheet("background: transparent; border: none;");

        auto *titleCol = new QVBoxLayout();
        titleCol->setSpacing(2);
        auto *brandLbl = new QLabel("Quanalv Browse", header);
        brandLbl->setStyleSheet(
            "color: #FFFFFF; background: transparent; border: none; "
            "font-size: 19px; font-weight: 700; letter-spacing: 0.3px;"
        );
        auto *subLbl = new QLabel("Who's browsing today? Choose a profile to continue.", header);
        subLbl->setStyleSheet(
            "color: #CBD5E1; background: transparent; border: none; font-size: 12px;"
        );
        titleCol->addWidget(brandLbl);
        titleCol->addWidget(subLbl);

        m_toggleAddBtn = new QPushButton("+ Add User", header);
        m_toggleAddBtn->setCursor(Qt::PointingHandCursor);
        m_toggleAddBtn->setFixedHeight(36);
        m_toggleAddBtn->setStyleSheet(
            "QPushButton { background: #FFFFFF; color: #0B192C; border: 1px solid #CBD5E1; "
            "  border-radius: 0px; padding: 0 18px; font-size: 13px; font-weight: 700; }"
            "QPushButton:hover { background: #EBF3FE; border-color: #5C8EC4; }"
        );

        headerLayout->addWidget(logo);
        headerLayout->addLayout(titleCol);
        headerLayout->addStretch();
        headerLayout->addWidget(m_toggleAddBtn);
        root->addWidget(header);

        // Inline Quick Add User drawer (same screen, clean white surface)
        m_addPanel = new QWidget(this);
        m_addPanel->setStyleSheet(
            "background: #FFFFFF; border-bottom: 2px solid #102542;"
        );
        auto *addOuter = new QVBoxLayout(m_addPanel);
        addOuter->setContentsMargins(28, 16, 28, 16);
        addOuter->setSpacing(10);

        auto *addTitle = new QLabel("Create a New User Profile", m_addPanel);
        addTitle->setStyleSheet(
            "color: #0B192C; background: transparent; border: none; font-size: 13px; font-weight: 700;"
        );
        addOuter->addWidget(addTitle);

        auto *addRow = new QHBoxLayout();
        addRow->setSpacing(10);

        m_nameInput = new QLineEdit(m_addPanel);
        m_nameInput->setPlaceholderText("Enter name (e.g. Work, School, Guest)");

        auto *swatchBox = new QHBoxLayout();
        swatchBox->setSpacing(6);
        m_swatchGroup = new QButtonGroup(this);
        m_swatchGroup->setExclusive(true);
        for (int i = 0; i < static_cast<int>(kSwatches.size()); ++i) {
            const auto &sw = kSwatches[i];
            auto *btn = new QPushButton(m_addPanel);
            btn->setCheckable(true);
            btn->setFixedSize(26, 26);
            btn->setToolTip(sw.label);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setProperty("swatchHex", QString::fromLatin1(sw.hex));
            btn->setStyleSheet(QString(
                "QPushButton { background: %1; border: 2px solid transparent; border-radius: 0px; }"
                "QPushButton:checked { border: 2px solid #0B192C; }"
                "QPushButton:hover { border: 2px solid #64748B; }"
            ).arg(sw.hex));
            if (i == 0) {
                btn->setChecked(true);
            }
            m_swatchGroup->addButton(btn, i);
            swatchBox->addWidget(btn);
        }

        auto *createOpenBtn = new QPushButton("Create & Open", m_addPanel);
        createOpenBtn->setCursor(Qt::PointingHandCursor);
        createOpenBtn->setFixedHeight(36);
        createOpenBtn->setStyleSheet(
            "QPushButton { background: #102542; color: #FFFFFF; border: 1px solid #0B192C; "
            "  border-radius: 0px; padding: 0 16px; font-size: 12px; font-weight: 700; }"
            "QPushButton:hover { background: #1E3A5F; }"
        );

        auto *createBtn = new QPushButton("Create", m_addPanel);
        createBtn->setCursor(Qt::PointingHandCursor);
        createBtn->setFixedHeight(36);
        createBtn->setStyleSheet(
            "QPushButton { background: #F8FAFC; color: #0B192C; border: 1px solid #CBD5E1; "
            "  border-radius: 0px; padding: 0 14px; font-size: 12px; font-weight: 600; }"
            "QPushButton:hover { background: #E2E8F0; border-color: #102542; }"
        );

        auto *cancelAddBtn = new QPushButton("Cancel", m_addPanel);
        cancelAddBtn->setCursor(Qt::PointingHandCursor);
        cancelAddBtn->setFixedHeight(36);
        cancelAddBtn->setStyleSheet(
            "QPushButton { background: transparent; color: #64748B; border: 1px solid #E2E8F0; "
            "  border-radius: 0px; padding: 0 12px; font-size: 12px; font-weight: 600; }"
            "QPushButton:hover { background: #F1F5F9; color: #0F172A; }"
        );

        addRow->addWidget(m_nameInput, 1);
        addRow->addLayout(swatchBox);
        addRow->addWidget(createBtn);
        addRow->addWidget(createOpenBtn);
        addRow->addWidget(cancelAddBtn);
        addOuter->addLayout(addRow);

        m_addPanel->hide();
        root->addWidget(m_addPanel);

        // Scrollable profile cards canvas
        auto *scroll = new QScrollArea(this);
        scroll->setWidgetResizable(true);
        m_gridHost = new QWidget(scroll);
        m_gridHost->setStyleSheet("background: #F1F5F9;");
        m_grid = new QGridLayout(m_gridHost);
        m_grid->setContentsMargins(32, 28, 32, 28);
        m_grid->setHorizontalSpacing(20);
        m_grid->setVerticalSpacing(20);
        scroll->setWidget(m_gridHost);
        root->addWidget(scroll, 1);

        // Subtle footer strip
        auto *footer = new QWidget(this);
        footer->setFixedHeight(40);
        footer->setStyleSheet("background: #FFFFFF; border-top: 1px solid #CBD5E1;");
        auto *footerLayout = new QHBoxLayout(footer);
        footerLayout->setContentsMargins(28, 0, 28, 0);
        auto *hint = new QLabel(
            "Each profile keeps its own bookmarks, history, passwords, cookies, and tabs.",
            footer
        );
        hint->setStyleSheet("color: #64748B; background: transparent; font-size: 12px;");
        footerLayout->addWidget(hint);
        footerLayout->addStretch();
        root->addWidget(footer);

        connect(m_toggleAddBtn, &QPushButton::clicked, this, [this]() {
            const bool show = !m_addPanel->isVisible();
            m_addPanel->setVisible(show);
            if (show) {
                m_nameInput->clear();
                m_nameInput->setFocus();
            }
        });
        connect(cancelAddBtn, &QPushButton::clicked, this, [this]() {
            m_addPanel->hide();
        });

        auto doCreate = [this](bool openImmediately) {
            const QString name = m_nameInput->text().trimmed();
            if (name.isEmpty()) {
                m_nameInput->setFocus();
                return;
            }
            QString color = "#102542";
            if (auto *checked = m_swatchGroup->checkedButton()) {
                color = checked->property("swatchHex").toString();
            }
            const BrowserProfile created = ProfileManager::createProfile(name, color);
            m_addPanel->hide();
            if (openImmediately) {
                m_selected = created;
                accept();
                return;
            }
            rebuildCards();
        };
        connect(createBtn, &QPushButton::clicked, this, [doCreate]() { doCreate(false); });
        connect(createOpenBtn, &QPushButton::clicked, this, [doCreate]() { doCreate(true); });
        connect(m_nameInput, &QLineEdit::returnPressed, this, [doCreate]() { doCreate(true); });

        rebuildCards();
    }

    BrowserProfile selectedProfile() const { return m_selected; }

private:
    static void addCardShadow(QWidget *card) {
        auto *shadow = new QGraphicsDropShadowEffect(card);
        shadow->setBlurRadius(16);
        shadow->setOffset(0, 3);
        shadow->setColor(QColor(15, 23, 42, 22));
        card->setGraphicsEffect(shadow);
    }

    void rebuildCards() {
        while (QLayoutItem *item = m_grid->takeAt(0)) {
            if (QWidget *w = item->widget()) {
                w->deleteLater();
            }
            delete item;
        }

        const QVector<BrowserProfile> profiles = ProfileManager::loadProfiles();
        constexpr int kColumns = 3;
        int idx = 0;

        for (const BrowserProfile &prof : profiles) {
            auto launchProf = [this, prof]() {
                m_selected = prof;
                accept();
            };

            auto *card = new ClickableCard(launchProf, m_gridHost);
            card->setFixedSize(228, 224);
            card->setStyleSheet(
                "QFrame { background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 0px; }"
                "QFrame:hover { border: 1px solid #102542; }"
            );
            addCardShadow(card);

            auto *cardRoot = new QVBoxLayout(card);
            cardRoot->setContentsMargins(0, 0, 0, 0);
            cardRoot->setSpacing(0);

            // Top accent color stripe
            auto *stripe = new QWidget(card);
            stripe->setFixedHeight(5);
            stripe->setStyleSheet(QString("background: %1; border: none;").arg(prof.color));
            cardRoot->addWidget(stripe);

            auto *body = new QVBoxLayout();
            body->setContentsMargins(16, 10, 16, 16);
            body->setSpacing(8);

            // Top mini-row for subtle delete icon when >1 profile
            auto *topMini = new QHBoxLayout();
            topMini->setContentsMargins(0, 0, 0, 0);
            topMini->addStretch();
            if (profiles.size() > 1) {
                auto *delBtn = new QPushButton("×", card);
                delBtn->setFixedSize(22, 22);
                delBtn->setToolTip("Remove profile");
                delBtn->setCursor(Qt::PointingHandCursor);
                delBtn->setStyleSheet(
                    "QPushButton { background: transparent; color: #94A3B8; border: none; "
                    "  font-size: 15px; font-weight: 700; padding: 0; }"
                    "QPushButton:hover { background: #FEF2F2; color: #DC2626; }"
                );
                connect(delBtn, &QPushButton::clicked, this, [this, prof]() {
                    const auto reply = QMessageBox::question(
                        this,
                        "Remove Profile",
                        QString("Remove profile \"%1\" from the list?").arg(prof.name),
                        QMessageBox::Yes | QMessageBox::No,
                        QMessageBox::No
                    );
                    if (reply == QMessageBox::Yes) {
                        ProfileManager::removeProfile(prof.id);
                        rebuildCards();
                    }
                });
                topMini->addWidget(delBtn);
            } else {
                auto *spacer = new QWidget(card);
                spacer->setFixedHeight(22);
                spacer->setStyleSheet("background: transparent; border: none;");
                topMini->addWidget(spacer);
            }
            body->addLayout(topMini);

            // Crisp square monogram badge
            const QString initial = prof.name.trimmed().isEmpty()
                ? QStringLiteral("U")
                : prof.name.trimmed().left(1).toUpper();
            auto *avatar = new QLabel(initial, card);
            avatar->setFixedSize(64, 64);
            avatar->setAlignment(Qt::AlignCenter);
            avatar->setStyleSheet(QString(
                "background: %1; color: #FFFFFF; font-size: 26px; font-weight: 700; "
                "border: none; border-radius: 0px;"
            ).arg(prof.color));

            auto *nameLbl = new QLabel(prof.name, card);
            nameLbl->setAlignment(Qt::AlignCenter);
            nameLbl->setStyleSheet(
                "color: #0B192C; background: transparent; border: none; "
                "font-size: 15px; font-weight: 700;"
            );

            auto *metaLbl = new QLabel(
                prof.id == "personal" ? "Default profile" : "Local profile",
                card
            );
            metaLbl->setAlignment(Qt::AlignCenter);
            metaLbl->setStyleSheet(
                "color: #64748B; background: transparent; border: none; font-size: 11px;"
            );

            auto *openBtn = new QPushButton("Continue", card);
            openBtn->setCursor(Qt::PointingHandCursor);
            openBtn->setFixedHeight(34);
            openBtn->setStyleSheet(
                "QPushButton { background: #102542; color: #FFFFFF; border: 1px solid #0B192C; "
                "  border-radius: 0px; font-size: 12px; font-weight: 700; }"
                "QPushButton:hover { background: #1E3A5F; }"
            );
            connect(openBtn, &QPushButton::clicked, this, launchProf);

            body->addWidget(avatar, 0, Qt::AlignHCenter);
            body->addWidget(nameLbl);
            body->addWidget(metaLbl);
            body->addStretch();
            body->addWidget(openBtn);
            cardRoot->addLayout(body, 1);

            m_grid->addWidget(card, idx / kColumns, idx % kColumns, Qt::AlignTop | Qt::AlignLeft);
            ++idx;
        }

        // Cohesive "+ Add User" card directly in the grid
        auto openAddDrawer = [this]() {
            m_addPanel->setVisible(true);
            m_nameInput->clear();
            m_nameInput->setFocus();
        };
        auto *addCard = new QFrame(m_gridHost);
        addCard->setFixedSize(228, 224);
        addCard->setStyleSheet(
            "QFrame { background: #F8FAFC; border: 2px dashed #CBD5E1; border-radius: 0px; }"
            "QFrame:hover { background: #FFFFFF; border-color: #102542; }"
        );
        auto *addCardLayout = new QVBoxLayout(addCard);
        addCardLayout->setContentsMargins(16, 28, 16, 16);
        addCardLayout->setSpacing(10);

        auto *plusBadge = new QLabel("+", addCard);
        plusBadge->setFixedSize(56, 56);
        plusBadge->setAlignment(Qt::AlignCenter);
        plusBadge->setStyleSheet(
            "background: #EBF3FE; color: #102542; font-size: 28px; font-weight: 700; "
            "border: 1px solid #CBD5E1; border-radius: 0px;"
        );

        auto *addCardTitle = new QLabel("Add User", addCard);
        addCardTitle->setAlignment(Qt::AlignCenter);
        addCardTitle->setStyleSheet(
            "color: #0B192C; background: transparent; border: none; font-size: 14px; font-weight: 700;"
        );

        auto *addCardDesc = new QLabel("Separate tabs & data", addCard);
        addCardDesc->setAlignment(Qt::AlignCenter);
        addCardDesc->setStyleSheet(
            "color: #64748B; background: transparent; border: none; font-size: 11px;"
        );

        auto *addCardBtn = new QPushButton("+ New Profile", addCard);
        addCardBtn->setCursor(Qt::PointingHandCursor);
        addCardBtn->setFixedHeight(34);
        addCardBtn->setStyleSheet(
            "QPushButton { background: #FFFFFF; color: #102542; border: 1px solid #102542; "
            "  border-radius: 0px; font-size: 12px; font-weight: 700; }"
            "QPushButton:hover { background: #102542; color: #FFFFFF; }"
        );
        connect(addCardBtn, &QPushButton::clicked, this, openAddDrawer);

        addCardLayout->addWidget(plusBadge, 0, Qt::AlignHCenter);
        addCardLayout->addWidget(addCardTitle);
        addCardLayout->addWidget(addCardDesc);
        addCardLayout->addStretch();
        addCardLayout->addWidget(addCardBtn);

        m_grid->addWidget(addCard, idx / kColumns, idx % kColumns, Qt::AlignTop | Qt::AlignLeft);
        m_grid->setRowStretch((idx / kColumns) + 1, 1);
        m_grid->setColumnStretch(kColumns, 1);
    }

    QPushButton *m_toggleAddBtn = nullptr;
    QWidget *m_addPanel = nullptr;
    QLineEdit *m_nameInput = nullptr;
    QButtonGroup *m_swatchGroup = nullptr;
    QWidget *m_gridHost = nullptr;
    QGridLayout *m_grid = nullptr;
    BrowserProfile m_selected;
};

} // namespace

QVector<BrowserProfile> ProfileManager::loadProfiles() {
    QVector<BrowserProfile> list;
    QFile file(profilesFilePath());
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isArray()) {
            for (const QJsonValue &val : doc.array()) {
                const QJsonObject obj = val.toObject();
                const QString id = obj.value("id").toString().trimmed();
                const QString name = obj.value("name").toString().trimmed();
                const QString color = obj.value("color").toString("#102542").trimmed();
                if (!id.isEmpty() && !name.isEmpty()) {
                    list.push_back({id, name, color.isEmpty() ? QStringLiteral("#102542") : color});
                }
            }
        }
    }

    if (list.isEmpty()) {
        list.push_back({"personal", "Personal", "#102542"});
        saveProfiles(list);
    }
    return list;
}

void ProfileManager::saveProfiles(const QVector<BrowserProfile> &profiles) {
    QJsonArray arr;
    for (const BrowserProfile &p : profiles) {
        QJsonObject obj;
        obj["id"] = p.id;
        obj["name"] = p.name;
        obj["color"] = p.color;
        arr.append(obj);
    }

    QFile file(profilesFilePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    }
}

BrowserProfile ProfileManager::createProfile(const QString &name, const QString &color) {
    QVector<BrowserProfile> list = loadProfiles();
    BrowserProfile p;
    p.id = sanitizeProfileId(name);
    p.name = name.trimmed().isEmpty() ? QStringLiteral("User") : name.trimmed();
    p.color = color.trimmed().isEmpty() ? QStringLiteral("#102542") : color.trimmed();
    list.push_back(p);
    saveProfiles(list);
    QDir().mkpath(profileDataDir(p.id));
    return p;
}

bool ProfileManager::removeProfile(const QString &id) {
    QVector<BrowserProfile> list = loadProfiles();
    if (list.size() <= 1) {
        return false;
    }
    QVector<BrowserProfile> kept;
    bool removed = false;
    for (const BrowserProfile &p : list) {
        if (p.id == id && !removed) {
            removed = true;
            continue;
        }
        kept.push_back(p);
    }
    if (removed) {
        saveProfiles(kept);
    }
    return removed;
}

void ProfileManager::setActiveProfile(const BrowserProfile &profile) {
    g_activeProfile = profile;
    if (g_activeProfile.id.isEmpty()) {
        g_activeProfile.id = "personal";
    }
    if (g_activeProfile.name.isEmpty()) {
        g_activeProfile.name = "Personal";
    }
    QDir().mkpath(profileDataDir(g_activeProfile.id));
}

BrowserProfile ProfileManager::activeProfile() {
    return g_activeProfile;
}

QString ProfileManager::profileDataDir(const QString &id) {
    const QString safeId = id.trimmed().isEmpty() ? QStringLiteral("personal") : id.trimmed();
    const QString dir = baseAppDataDir() + "/profiles/" + safeId;
    QDir().mkpath(dir);
    return dir;
}

QString ProfileManager::activeDataDir() {
    return profileDataDir(g_activeProfile.id);
}

bool ProfileManager::execProfilePicker(QWidget *parent) {
    ProfilePickerDialog dialog(parent);
    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }
    setActiveProfile(dialog.selectedProfile());
    return true;
}
