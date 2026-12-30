
#pragma once

/**
 * RecentsHelper provides common related methods.
 */
class RecentsHelper {

    public:
        struct ProcessInfo {
            bool isPidValid = false;
            int pid = -1;
        };

        // Tiling Window managers.
        static inline const QStringList RECENTS_NAMES = {
            "one", "two", "three", "four",
            "five", "six", "seven", "eight" };

        /**
         * Constructor.
         */
        RecentsHelper();

        /**
         * Destructor.
         */
        ~RecentsHelper();

        /**
         * Helper method to determine the apps recents name.
         */
        QString getAppRecentsName();

    private:

        /**
         * Helper to return the path of this apps lock directory.
         */
        QString getAppLockPathName();

        /**
         * Helper to return the name of a recents lock file.
         */
        QString getRecentsLockFileName(const QString recentsName);

        /**
         * Attempt to lock a recents name.
         */
        int tryLockRecentsName(const QString recentsName);

        /**
         * Members.
         */
        QString mRecentsName = "";
        int mRecentsFD = -1;
};
