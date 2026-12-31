#include "NewTabPage.h"

namespace NewTabPage {

QUrl url() {
    return QUrl(QStringLiteral("qrc:/newtab.html"));
}

bool isNewTabUrl(const QUrl &candidate) {
    return candidate == url() ||
           (candidate.scheme() == QLatin1String("qrc") &&
            candidate.path() == QLatin1String("/newtab.html"));
}

} // namespace NewTabPage
