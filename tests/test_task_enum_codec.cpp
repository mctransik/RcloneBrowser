#include "job_options.h"
#include "task_enum_codec.h"

#include <QByteArray>
#include <QDataStream>
#include <QtTest>
#include <stdexcept>

class TestTaskEnumCodec : public QObject {
  Q_OBJECT

private slots:
  void acceptsAllStoredEnumTypes() {
    QByteArray bytes;
    QDataStream writer(&bytes, QIODevice::WriteOnly);
    writer.setVersion(QDataStream::Qt_5_2);
    // Match the integer layout of historical tasks.bin.
    writer << quint32(JobOptions::Sync) << quint32(JobOptions::Download)
           << quint32(JobOptions::Before)
           << quint32(JobOptions::ChecksumIgnoreSize);
    QCOMPARE(writer.status(), QDataStream::Ok);

    QDataStream reader(&bytes, QIODevice::ReadOnly);
    reader.setVersion(QDataStream::Qt_5_2);
    JobOptions::Operation operation = JobOptions::UnknownOp;
    JobOptions::JobType type = JobOptions::UnknownJobType;
    JobOptions::SyncTiming timing = JobOptions::UnknownTiming;
    JobOptions::CompareOption compare = JobOptions::SizeAndModTime;

    TaskEnumCodec::read(reader, operation, JobOptions::Sync);
    TaskEnumCodec::read(reader, type, JobOptions::Download);
    TaskEnumCodec::read(reader, timing, JobOptions::UnknownTiming);
    TaskEnumCodec::read(reader, compare, JobOptions::ChecksumIgnoreSize);
    QCOMPARE(reader.status(), QDataStream::Ok);
    QCOMPARE(operation, JobOptions::Sync);
    QCOMPARE(type, JobOptions::Download);
    QCOMPARE(timing, JobOptions::Before);
    QCOMPARE(compare, JobOptions::ChecksumIgnoreSize);
  }

  void existingEnumSerializationIsCompatible() {
    QByteArray bytes;
    QDataStream writer(&bytes, QIODevice::WriteOnly);
    writer.setVersion(QDataStream::Qt_5_2);
    writer << JobOptions::Sync << JobOptions::Download;
    QCOMPARE(writer.status(), QDataStream::Ok);

    QDataStream reader(&bytes, QIODevice::ReadOnly);
    reader.setVersion(QDataStream::Qt_5_2);
    JobOptions::Operation operation = JobOptions::UnknownOp;
    JobOptions::JobType type = JobOptions::UnknownJobType;
    TaskEnumCodec::read(reader, operation, JobOptions::Sync);
    TaskEnumCodec::read(reader, type, JobOptions::Download);
    QCOMPARE(reader.status(), QDataStream::Ok);
    QCOMPARE(operation, JobOptions::Sync);
    QCOMPARE(type, JobOptions::Download);
  }

  void rejectsInvalidValueAndKeepsOriginal() {
    for (quint32 invalid : {quint32(99), quint32(0xffffffff)}) {
      QByteArray bytes;
      QDataStream writer(&bytes, QIODevice::WriteOnly);
      writer.setVersion(QDataStream::Qt_5_2);
      writer << invalid;
      JobOptions::Operation operation = JobOptions::Copy;
      QDataStream reader(&bytes, QIODevice::ReadOnly);
      reader.setVersion(QDataStream::Qt_5_2);
      bool rejected = false;
      try {
        TaskEnumCodec::read(reader, operation, JobOptions::Sync);
      } catch (const std::runtime_error &) {
        rejected = true;
      }
      QVERIFY(rejected);
      QCOMPARE(operation, JobOptions::Copy);
    }
  }

  void truncatedEnumDoesNotChangeValue() {
    QByteArray bytes = QByteArray::fromHex("000001");
    QDataStream reader(&bytes, QIODevice::ReadOnly);
    reader.setVersion(QDataStream::Qt_5_2);
    JobOptions::JobType type = JobOptions::Upload;
    TaskEnumCodec::read(reader, type, JobOptions::Download);
    QCOMPARE(reader.status(), QDataStream::ReadPastEnd);
    QCOMPARE(type, JobOptions::Upload);
  }
};

QTEST_GUILESS_MAIN(TestTaskEnumCodec)
#include "test_task_enum_codec.moc"
