#include "crash_handler.h"

#include <array>
#include <csignal>
#include <cstdio>
#include <exception>

#include <QDataStream>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QProcess>
#include <QtEnvironmentVariables>
#include <charconv>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "buildinfo.h"
#include "instance_info.h"

void env_write_int(char *buf, size_t buf_size, int value) {
  auto len = std::strlen(buf);
  auto [ptr, ec] =
      std::to_chars(buf + len, buf + buf_size - 1, value); // NOLINT
  if (ec == std::errc()) {
    *ptr = '\0';
  } else {
    perror("env_write_int: buffer overflow\n");
    _exit(-1);
  }
}

void signal_handler(int sig, siginfo_t *info, void *context) {
  sigset_t set;
  sigfillset(&set);
  sigprocmask(SIG_UNBLOCK, &set, nullptr);

  // TODO: stack trace
  if (ns::crash::CrashInfo::instance.trace_fd != -1) {}

  std::array<char, 4096> self_exe{};
  if (readlink("/proc/self/exe", self_exe.data(), self_exe.size() - 1) == -1) {
    perror("Unable to find crash handle executable.\n");
    _exit(-1);
  }

  std::array<char *, 2> args{self_exe.data(), nullptr};

  std::array<char *, 4096> env{};
  size_t                   env_index = 0;

  std::array<char, 48> env_fd_info_str{"__NS_CRASH_INFO_FD="};
  env_write_int(env_fd_info_str.data(), env_fd_info_str.size(),
                dup(ns::crash::CrashInfo::instance.info_fd));
  env.at(env_index) = env_fd_info_str.data();
  env_index++;

  std::array<char, 48> env_sig_str{"__NS_CRASH_SIGNAL="};
  env_write_int(env_sig_str.data(), env_sig_str.size(), sig);
  env.at(env_index) = env_sig_str.data();
  env_index++;

  auto populateEnv = [&] {
    auto senvi = 0;
    while (env_index != 4095) {
      auto var = environ[senvi++]; // NOLINT
      if (var == nullptr) break;
      env.at(env_index++) = var;
    }

    env.at(env_index) = nullptr;
  };

  auto pid = fork();

  if (pid == -1) {
    perror("Failed forking process.");
    _exit(-1);
  } else if (pid == 0) { // Child
    std::array<char, 48> log_fd_str{"__NS_CRASH_LOG_FD="};
    env_write_int(log_fd_str.data(), log_fd_str.size(),
                  dup(ns::crash::CrashInfo::instance.trace_fd));

    populateEnv();
    execve(self_exe.data(), args.data(), env.data());

    perror("Failed to launch crash reporter.\n");
    _exit(-1);
  } else { // parent
    waitpid(pid, nullptr, 0);
    _exit(sig);
  }
}

void handleCppTerminate() {
  if (auto ptr = std::current_exception()) {
    try {
      std::rethrow_exception(ptr);
    } catch (std::exception &e) {
      qFatal().nospace() << "Uncaught exception: " << e.what();
    } catch (...) {
      qFatal() << "Uncaught unknown exception.";
    }
  }

  qFatal() << "Terminate called without an active exception.";
}

void store_instance_info(const InstanceInfo &info) {
  using namespace ns::crash;
  CrashInfo::instance.info_fd = memfd_create("ns:instance_info", MFD_CLOEXEC);

  if (CrashInfo::instance.info_fd == -1) {
    qCritical() << "Unable to store instance information, crash handling will "
                   "not work.";
    return;
  }

  QFile file;
  if (!file.open(CrashInfo::instance.info_fd, QFile::ReadWrite)) {
    qCritical() << "Unable to open memfd allocated instance info, crash "
                   "handling will not work.";
    return;
  }

  QDataStream ds(&file);
  ds << info;
  file.flush();
}

namespace ns::crash {
void init_crash_handler() {
  CrashInfo::instance.trace_fd = memfd_create("ns:stacktrace", MFD_CLOEXEC);
  if (CrashInfo::instance.trace_fd == -1) {
    qCritical() << "Unable to create stack trace fd.";
  }

  // TODO: preallocate trace buffers

  auto ss     = stack_t();
  ss.ss_sp    = new char[SIGSTKSZ];
  ss.ss_size  = SIGSTKSZ;
  ss.ss_flags = 0;
  sigaltstack(&ss, nullptr);

  struct sigaction sa{};
  sa.sa_sigaction = &signal_handler;
  sa.sa_flags     = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
  sigemptyset(&sa.sa_mask);

  sigaction(SIGSEGV, &sa, nullptr);
  sigaction(SIGABRT, &sa, nullptr);
  sigaction(SIGFPE, &sa, nullptr);
  sigaction(SIGILL, &sa, nullptr);
  sigaction(SIGBUS, &sa, nullptr);
  sigaction(SIGTRAP, &sa, nullptr);

  std::set_terminate(&handleCppTerminate);
}

static QString record_crash_info(const QDir &dir, const InstanceInfo &info) {
  if (!dir.mkpath(".")) {
    qCritical() << "Failed creating folder to save crash information.";
    return {};
  }

  auto crashSignal = qEnvironmentVariableIntValue("__NS_CRASH_SIGNAL");
  auto crashLogFd  = qEnvironmentVariableIntValue("__NS_CRASH_LOG_FD");

  auto logDupFd = dup(crashLogFd);

  QFile infoFile{dir.filePath(QString("%1.txt").arg(info.instanceId))};

  if (!infoFile.open(QFile::WriteOnly)) {
    qCritical() << "Unable to open crash file" << infoFile.fileName();
  } else {
    QTextStream s{&infoFile};

    const QString strFormat{"yyyy.MM.dd hh:mm:ss"};
    auto          now = QDateTime::currentDateTime();

    s << "[INSTALLATION INFO]\n";
    s << "Nightshell version: " << NS_VERSION << "\n";
    s << "Qt version: " << qVersion() << "\n";

    s << "\n[/etc/os-release]\n";

    QFile osRelease{"/etc/os-release"};
    if (osRelease.open(QFile::ReadOnly)) {
      s << osRelease.readAll() << "\n";
      osRelease.close();
    } else {
      s << "UNKNOWN\n";
    }

    s << "[CRASH CONTEXT]\n";
    s << "Signal: " << crashSignal << " (" << strsignal(crashSignal) << ")\n";
    s << "Instance ID: " << info.instanceId << "\n";
    s << "Launch time: " << info.launchTime.toString(strFormat) << " "
      << info.launchTime.timeZone().displayName(QTimeZone::StandardTime,
                                                QTimeZone::OffsetName)
      << "\n";
    s << "Crash time: " << now.toString(strFormat) << " "
      << now.timeZone().displayName(QTimeZone::StandardTime,
                                    QTimeZone::OffsetName)
      << "\n";

    s << "\n[STACK TRACE]\n";
    s << "(not available)\n";

    infoFile.close();

    return infoFile.fileName();
  }

  return {};
}

bool check_is_crash() {
  auto csig = qEnvironmentVariable("__NS_CRASH_SIGNAL");
  if (csig.isEmpty()) return false;

  qCritical() << "Nightshell crashed with signal" << csig;
  qCritical() << "Attempting to generate crash log...";

  InstanceInfo info;

  {
    bool ok      = false;
    auto info_fd = qEnvironmentVariableIntValue("__NS_CRASH_INFO_FD", &ok);

    if (!ok) {
      qFatal() << "Failed fetching crash info fd.";
    }

    QFile file;
    if (!file.open(info_fd, QFile::ReadOnly, QFile::AutoCloseHandle)) {
      qFatal() << "Failed opening crash info fd";
    }

    file.seek(0);
    QDataStream ds{&file};
    ds >> info;
  }

  auto crashDir = get_crash_dir(info.instanceId);
  auto f        = record_crash_info(crashDir, info);

  qCritical() << "Crash log saved to" << f;

  QStringList args;
  args << "-l" << f;
  const QString crashProgram{"nightshell_crash_reporter"};
  auto          succ = QProcess::startDetached(crashProgram, args);

  if (!succ) {
    succ = QProcess::startDetached("./" + crashProgram, args);
    if (!succ) {
      qCritical() << "Unable to launch crash reporter.";
    }
  }

  return true;
}
} // namespace ns::crash
