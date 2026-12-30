#include "PackageVerifier.h"

#include <QCryptographicHash>
#include <QFile>
#include <QRegularExpression>

QString PackageVerifier::computeSha256(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        return QString();
    }
    return QString::fromLatin1(hash.result().toHex());
}

bool PackageVerifier::verifyFile(const QString &filePath, const QString &expectedHex) {
    const QString cleanExpected = expectedHex.trimmed().toLower();
    if (cleanExpected.size() != 64) {
        return false;
    }
    const QString actual = computeSha256(filePath);
    if (actual.size() != 64) {
        return false;
    }
    // Constant-time comparison
    int diff = 0;
    for (int i = 0; i < 64; ++i) {
        diff |= (actual.at(i).unicode() ^ cleanExpected.at(i).unicode());
    }
    return diff == 0;
}

bool PackageVerifier::verifyWithChecksumFile(const QString &filePath,
                                             const QString &sha256FilePath) {
    QFile sumFile(sha256FilePath);
    if (!sumFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    const QString content = QString::fromUtf8(sumFile.readAll()).trimmed();
    const QStringList tokens = content.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (tokens.isEmpty()) {
        return false;
    }
    return verifyFile(filePath, tokens.first());
}
