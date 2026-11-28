#pragma once
#include "job_options.h"
#include <qfile.h>

class ListOfJobOptions : public QObject {
  Q_OBJECT

protected:
  ~ListOfJobOptions() = default;
  ListOfJobOptions();

public:
  static ListOfJobOptions *getInstance();
  // True only if tasks.bin was successfully updated.
  // On failure, a newly added item or a removed item is rolled back.
  // Editing callers must restore the previous JobOptions fields themselves.
  bool Persist(JobOptions *jo);
  bool Forget(JobOptions *jo);
  QList<JobOptions *> &getTasks() { return tasks; }
  // On an existing unreadable task file, saving/deleting must remain disabled
  // until recovery. No automatic replacement of the source file.
  bool isRecoveryReadOnly() const { return recoveryReadOnly; }

signals:
  void tasksListUpdated();

private:
  static ListOfJobOptions *SavedJobOptions;
  static const QString persistenceFileName;
  static bool RestoreFromUserData(ListOfJobOptions &dataIn);
  static QString GetPersistenceFilePath();

  QList<JobOptions *> tasks;
  bool recoveryReadOnly = false; // blocks all disk mutations after load errors
  bool PersistToUserData();
};
