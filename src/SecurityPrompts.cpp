#include "SecurityPrompts.h"

#include <QAuthenticator>
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWebEngineCertificateError>
#include <QWebEnginePage>
#include <QWebEngineView>
#include <memory>

namespace {

QString lightDialogStyleSheet() {
    return QStringLiteral(
        "QDialog { background: #FFFFFF; color: #0F172A; }"
        "QLabel { color: #0F172A; background: transparent; }"
        "QLabel#eyebrow { color: #B91C1C; font-size: 11px; font-weight: 700; letter-spacing: 0.06em; }"
        "QLabel#heading { color: #0B192C; font-size: 17px; font-weight: 700; }"
        "QLabel#lead { color: #475569; font-size: 13px; }"
        "QLabel#fieldLabel { color: #334155; font-size: 12px; font-weight: 600; }"
        "QWidget#infoBox { background: #F8FAFC; border: 1px solid #CBD5E1; border-radius: 0px; }"
        "QLineEdit { background: #FFFFFF; color: #0F172A; border: 1px solid #94A3B8; "
        "  border-radius: 0px; padding: 6px 8px; font-size: 13px; min-width: 260px; }"
        "QLineEdit:focus { border-color: #102542; }"
        "QPushButton { background: #FFFFFF; color: #0B192C; border: 1px solid #CBD5E1; "
        "  border-radius: 0px; padding: 7px 14px; font-size: 13px; font-weight: 600; }"
        "QPushButton:hover { background: #F1F5F9; border-color: #94A3B8; }"
        "QPushButton#primary { background: #102542; color: #FFFFFF; border: 1px solid #0B192C; }"
        "QPushButton#primary:hover { background: #1E3A5F; }"
        "QPushButton#danger { background: #FFFFFF; color: #B91C1C; border: 1px solid #FCA5A5; }"
        "QPushButton#danger:hover { background: #FEF2F2; border-color: #B91C1C; }"
    );
}

void showCertificatePrompt(QWidget *parentWidget, const QWebEngineCertificateError &error) {
    auto deferred = std::make_shared<QWebEngineCertificateError>(error);
    deferred->defer();

    auto *dialog = new QDialog(parentWidget);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(true);
    dialog->setWindowTitle(QStringLiteral("Certificate Warning - Quanalv Browse"));
    dialog->setStyleSheet(lightDialogStyleSheet());
    dialog->setMinimumWidth(460);

    auto *root = new QVBoxLayout(dialog);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(12);

    auto *eyebrow = new QLabel(QStringLiteral("SECURITY WARNING"), dialog);
    eyebrow->setObjectName(QStringLiteral("eyebrow"));

    auto *heading = new QLabel(QStringLiteral("Your connection is not private"), dialog);
    heading->setObjectName(QStringLiteral("heading"));

    auto *lead = new QLabel(
        QStringLiteral("The security certificate for this site could not be verified. "
                       "Proceeding may expose your information."),
        dialog
    );
    lead->setObjectName(QStringLiteral("lead"));
    lead->setWordWrap(true);

    auto *infoBox = new QWidget(dialog);
    infoBox->setObjectName(QStringLiteral("infoBox"));
    auto *infoForm = new QFormLayout(infoBox);
    infoForm->setContentsMargins(12, 10, 12, 10);
    infoForm->setSpacing(6);

    const QString host = deferred->url().host().isEmpty()
        ? deferred->url().toString()
        : deferred->url().host();
    auto *hostVal = new QLabel(host, infoBox);
    hostVal->setTextInteractionFlags(Qt::TextSelectableByMouse);
    hostVal->setWordWrap(true);

    auto *errVal = new QLabel(deferred->description(), infoBox);
    errVal->setTextInteractionFlags(Qt::TextSelectableByMouse);
    errVal->setWordWrap(true);

    auto *hostLbl = new QLabel(QStringLiteral("Host:"), infoBox);
    hostLbl->setObjectName(QStringLiteral("fieldLabel"));
    auto *errLbl = new QLabel(QStringLiteral("Error:"), infoBox);
    errLbl->setObjectName(QStringLiteral("fieldLabel"));

    infoForm->addRow(hostLbl, hostVal);
    infoForm->addRow(errLbl, errVal);

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);
    btnRow->addStretch(1);

    auto *proceedBtn = new QPushButton(QStringLiteral("Proceed anyway"), dialog);
    proceedBtn->setObjectName(QStringLiteral("danger"));
    proceedBtn->setEnabled(deferred->isOverridable());
    if (!deferred->isOverridable()) {
        proceedBtn->setToolTip(QStringLiteral("This certificate error cannot be overridden."));
    }

    auto *backBtn = new QPushButton(QStringLiteral("Go back to safety"), dialog);
    backBtn->setObjectName(QStringLiteral("primary"));
    backBtn->setDefault(true);
    backBtn->setAutoDefault(true);

    btnRow->addWidget(proceedBtn);
    btnRow->addWidget(backBtn);

    root->addWidget(eyebrow);
    root->addWidget(heading);
    root->addWidget(lead);
    root->addWidget(infoBox);
    root->addLayout(btnRow);

    auto decided = std::make_shared<bool>(false);

    QObject::connect(proceedBtn, &QPushButton::clicked, dialog, [dialog, deferred, decided]() {
        if (!*decided && deferred->isOverridable()) {
            *decided = true;
            deferred->acceptCertificate();
        }
        dialog->accept();
    });

    QObject::connect(backBtn, &QPushButton::clicked, dialog, [dialog, deferred, decided]() {
        if (!*decided) {
            *decided = true;
            deferred->rejectCertificate();
        }
        dialog->reject();
    });

    QObject::connect(dialog, &QDialog::finished, dialog, [deferred, decided](int) {
        if (!*decided) {
            *decided = true;
            deferred->rejectCertificate();
        }
    });

    backBtn->setFocus();
    dialog->open();
}

void showAuthDialog(QWidget *parentWidget,
                    const QUrl &requestUrl,
                    QAuthenticator *authenticator,
                    const QString &proxyHost) {
    if (!authenticator) {
        return;
    }

    QDialog dialog(parentWidget);
    dialog.setModal(true);
    dialog.setWindowTitle(proxyHost.isEmpty()
        ? QStringLiteral("Sign in - Quanalv Browse")
        : QStringLiteral("Proxy Authentication - Quanalv Browse"));
    dialog.setStyleSheet(lightDialogStyleSheet());
    dialog.setMinimumWidth(380);

    auto *root = new QVBoxLayout(&dialog);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto *heading = new QLabel(
        proxyHost.isEmpty()
            ? QStringLiteral("Authentication required")
            : QStringLiteral("Proxy authentication required"),
        &dialog
    );
    heading->setObjectName(QStringLiteral("heading"));

    const QString target = proxyHost.isEmpty()
        ? (requestUrl.host().isEmpty() ? requestUrl.toString() : requestUrl.host())
        : proxyHost;
    QString detail = QStringLiteral("Enter your username and password for %1.").arg(target);
    if (!authenticator->realm().isEmpty()) {
        detail += QStringLiteral("\nRealm: %1").arg(authenticator->realm());
    }
    auto *lead = new QLabel(detail, &dialog);
    lead->setObjectName(QStringLiteral("lead"));
    lead->setWordWrap(true);

    auto *form = new QFormLayout();
    form->setSpacing(8);

    auto *userEdit = new QLineEdit(&dialog);
    userEdit->setPlaceholderText(QStringLiteral("Username"));
    userEdit->setText(authenticator->user());

    auto *passEdit = new QLineEdit(&dialog);
    passEdit->setPlaceholderText(QStringLiteral("Password"));
    passEdit->setEchoMode(QLineEdit::Password);

    auto *userLbl = new QLabel(QStringLiteral("Username:"), &dialog);
    userLbl->setObjectName(QStringLiteral("fieldLabel"));
    auto *passLbl = new QLabel(QStringLiteral("Password:"), &dialog);
    passLbl->setObjectName(QStringLiteral("fieldLabel"));

    form->addRow(userLbl, userEdit);
    form->addRow(passLbl, passEdit);

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);
    btnRow->addStretch(1);

    auto *cancelBtn = new QPushButton(QStringLiteral("Cancel"), &dialog);
    auto *acceptBtn = new QPushButton(QStringLiteral("Sign in"), &dialog);
    acceptBtn->setObjectName(QStringLiteral("primary"));
    acceptBtn->setDefault(true);
    acceptBtn->setAutoDefault(true);

    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(acceptBtn);

    root->addWidget(heading);
    root->addWidget(lead);
    root->addLayout(form);
    root->addLayout(btnRow);

    QObject::connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(acceptBtn, &QPushButton::clicked, &dialog, &QDialog::accept);

    userEdit->setFocus();
    if (dialog.exec() == QDialog::Accepted) {
        authenticator->setUser(userEdit->text());
        authenticator->setPassword(passEdit->text());
    } else {
        *authenticator = QAuthenticator();
    }
}

} // namespace

namespace SecurityPrompts {

void attach(QWebEngineView *view, QWebEnginePage *page) {
    if (!view || !page) {
        return;
    }

    QPointer<QWebEngineView> safeView(view);

    QObject::connect(page, &QWebEnginePage::certificateError, view,
                     [safeView](const QWebEngineCertificateError &error) {
        QWidget *parent = safeView ? safeView->window() : nullptr;
        showCertificatePrompt(parent, error);
    });

    QObject::connect(page, &QWebEnginePage::authenticationRequired, view,
                     [safeView](const QUrl &requestUrl, QAuthenticator *authenticator) {
        QWidget *parent = safeView ? safeView->window() : nullptr;
        showAuthDialog(parent, requestUrl, authenticator, QString());
    });

    QObject::connect(page, &QWebEnginePage::proxyAuthenticationRequired, view,
                     [safeView](const QUrl &requestUrl,
                                QAuthenticator *authenticator,
                                const QString &proxyHost) {
        QWidget *parent = safeView ? safeView->window() : nullptr;
        showAuthDialog(parent, requestUrl, authenticator, proxyHost);
    });
}

} // namespace SecurityPrompts
