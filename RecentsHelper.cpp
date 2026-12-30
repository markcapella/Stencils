
// App Headers.
#include "Global.h"

// Qt Headers.
#include <QDir>
#include <QFile>

// System Headers.
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

/**
 * RecentsHelper provides common related methods.
 */
RecentsHelper::RecentsHelper() {
}

/**
 * Release this instance's recents name.
 */
RecentsHelper::~RecentsHelper() {
    if (mRecentsFD != -1) {
        close(mRecentsFD);
    }
}

/**
 * Helper method to determine the apps recents name.
 */
QString
RecentsHelper::getAppRecentsName() {
    // Return value if already set.
    if (!mRecentsName.isEmpty()) {
        return mRecentsName;
    }

    // Create recents lock directory if not exist.
    const QString LOCK_PATH = getAppLockPathName();
    if (!QDir().mkpath(LOCK_PATH)) {
        const QString ERROR_MESSAGE = "Unable to create recents lock "
            "directory: " + LOCK_PATH;
        cout << endl << XCOLOR_RED << APP_NAME << ": " << ERROR_MESSAGE.
            toStdString() << "." << endl << endl;
        QMessageBox::information(NULL, APP_NAME, ERROR_MESSAGE);
        return "";
    }

    // Attempt to reserve each available recents name.
    for (const QString RECENTS_NAME : RECENTS_NAMES) {
        mRecentsFD = tryLockRecentsName(RECENTS_NAME);
        if (mRecentsFD != -1) {
            mRecentsName = RECENTS_NAME;
            return mRecentsName;
        }

        // Distinguish contention from an actual lock error.
        const int ERROR = errno;
        if (ERROR != EWOULDBLOCK && ERROR != EAGAIN) {
            const QString ERROR_MESSAGE = "Unable to reserve instance "
                "name " + RECENTS_NAME + ": " + QString::fromLocal8Bit(
                strerror(ERROR));
            cout << endl << XCOLOR_RED << APP_NAME << ": " << ERROR_MESSAGE.
                toStdString() << "." << endl << endl;
            QMessageBox::information(NULL, APP_NAME, ERROR_MESSAGE);
            return "";
        }
    }

    // No available recents names.
    const QString ERROR_MESSAGE = "Running the maximum amount of "
        "instances already, ( " + RECENTS_NAMES.last() + " ).";
    cout << endl << XCOLOR_RED << APP_NAME << ": " << ERROR_MESSAGE.
        toStdString() << "." << endl << endl;
    QMessageBox::information(NULL, APP_NAME, ERROR_MESSAGE);
    return "";
}

/**
 * Helper to return the path of this apps lock directory.
 */
QString
RecentsHelper::getAppLockPathName() {
    return QDir::homePath() + QStringLiteral("/.config/") +
        QString(APP_NAME) + QStringLiteral("/");
}

/**
 * Helper to return the name of a recents lock file.
 */
QString
RecentsHelper::getRecentsLockFileName(const QString recentsName) {
    return getAppLockPathName() + recentsName +
        QStringLiteral(".lock");
}

/**
 * Attempt to lock a recents name.
 */
int
RecentsHelper::tryLockRecentsName(const QString recentsName) {
    const QByteArray LOCK_FILE = QFile::encodeName(
        getRecentsLockFileName(recentsName));

    // Open or create the persistent lock file.
    const int FD = open(LOCK_FILE.constData(), O_CREAT | O_RDWR |
        O_CLOEXEC, 0644);
    if (FD == -1) {
        return -1;
    }

    // Acquire an exclusive, non-blocking lock.
    if (flock(FD, LOCK_EX | LOCK_NB) == 0) {
        return FD;
    }

    // Preserve the lock error before closing the descriptor.
    const int ERROR = errno;
    close(FD);
    errno = ERROR;

    return -1;
}
