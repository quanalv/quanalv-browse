#pragma once

#include <QString>

// Portable Qt 6.8+ cryptographic SHA-256 verifier for packages and updates
// (works identically on Linux, Windows, and FreeBSD / Molcore 1.0).
class PackageVerifier {
public:
    static QString computeSha256(const QString &filePath);
    static bool verifyFile(const QString &filePath, const QString &expectedHex);
    static bool verifyWithChecksumFile(const QString &filePath, const QString &sha256FilePath);
};
