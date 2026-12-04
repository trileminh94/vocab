// vocab — reminds you of the English words you are learning.

#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QResource>
#include <QTextStream>
#include <QUrl>

#include "backend.h"
#include "store.h"
#include "theme.h"
#include "translator.h"

static QJsonObject wordJson(const Word &w) {
    return {{"text", w.text},           {"meaning", w.meaning},
            {"context", w.context},     {"source", w.source},
            {"dueAt", w.dueAt.toString(Qt::ISODate)},
            {"reps", w.reps},           {"due", w.dueAt <= QDateTime::currentDateTime()}};
}

static void printJson(const QJsonObject &object) {
    QTextStream(stdout) << QJsonDocument(object).toJson(QJsonDocument::Compact) << "\n";
}

// Agent-facing commands print JSON on stdout, exit 0 on success and 1 with a
// message on stderr otherwise, so scripts never have to parse prose.
static int runCommand(const QString &command, const QStringList &args, QGuiApplication &app) {
    Q_UNUSED(app);
    Store store;

    if (command == "add") {
        QCommandLineParser parser;
        parser.addOptions({{{"w", "word"}, "The term to learn.", "text"},
                           {{"m", "meaning"}, "Gloss in the user's language.", "text"},
                           {{"c", "context"}, "Example sentence showing real usage.", "text"},
                           {{"s", "source"}, "Where the user met the word.", "text"}});
        parser.parse(QStringList{command} + args);
        Word w;
        w.text = parser.value("word");
        w.meaning = parser.value("meaning");
        w.context = parser.value("context");
        w.source = parser.value("source");
        w.addedAt = QDateTime::currentDateTime();
        w.dueAt = w.addedAt; // a new word is due immediately
        QString error;
        if (!store.add(w, &error)) {
            QTextStream(stderr) << error << "\n";
            return 1;
        }
        printJson(wordJson(w));
        return 0;
    }

    if (command == "list" || command == "due") {
        QJsonArray array;
        const auto words = command == "due" ? store.due() : store.sorted();
        for (const auto &w : words)
            array.append(wordJson(w));
        QTextStream(stdout) << QJsonDocument(array).toJson(QJsonDocument::Compact) << "\n";
        return 0;
    }

    if (command == "review" || command == "remove") {
        QCommandLineParser parser;
        parser.addOption({{"r", "result"}, "good or again (review only).", "result"});
        parser.addPositionalArgument("word", "The word to act on.");
        parser.parse(QStringList{command} + args);
        const QString text = parser.positionalArguments().value(0);
        const bool ok = command == "remove" ? store.remove(text) : store.review(text, parser.value("result"));
        if (!ok) {
            QTextStream(stderr) << "failed: " << command << " " << text << "\n";
            return 1;
        }
        QTextStream(stdout) << QJsonDocument(QJsonObject{{"ok", true}, {"word", text}}).toJson(QJsonDocument::Compact) << "\n";
        return 0;
    }

    if (command == "notify") {
        // One due word per reminder, oldest first; silence when caught up.
        const auto due = store.due();
        if (due.isEmpty())
            return 0;
        const Word w = due.first();
        QProcess notify;
        notify.start("notify-send", {"-a", "vocab", "-i", "vocab",
                                     w.text, w.meaning + "\n" + w.context});
        if (!notify.waitForFinished(5000)) {
            QTextStream(stderr) << "notify-send failed\n";
            return 1;
        }
        printJson(wordJson(w));
        return 0;
    }

    if (command == "skill" && args.value(0) == "install") {
        QResource resource(":/skill/SKILL.md");
        if (!resource.isValid()) {
            QTextStream(stderr) << "bundled skill missing\n";
            return 1;
        }
        const QString dir = QDir::homePath() + "/.pi/agent/skills/vocab";
        QDir().mkpath(dir);
        QFile file(dir + "/SKILL.md");
        if (!file.open(QIODevice::WriteOnly)) {
            QTextStream(stderr) << file.errorString() << "\n";
            return 1;
        }
        file.write(reinterpret_cast<const char *>(resource.data()), resource.size());
        file.close();
        QTextStream(stdout) << QJsonDocument(QJsonObject{{"ok", true}, {"path", dir + "/SKILL.md"}})
                                   .toJson(QJsonDocument::Compact)
                            << "\n";
        return 0;
    }

    QTextStream(stderr) << "usage: vocab [open] | add|list|due|review|remove|notify|skill install ...\n";
    return 1;
}

int main(int argc, char *argv[]) {
    const QStringList args = QStringList(argv + 1, argv + argc);
    const bool gui = args.isEmpty() || args.value(0) == "open";

    // Commands must run without a display (agents, systemd timers).
    if (!gui)
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName("vocab");
    app.setApplicationVersion("0.1.0");
    app.setDesktopFileName("vocab");
    app.setWindowIcon(QIcon::fromTheme("vocab"));

    if (!gui)
        return runCommand(args.value(0), args.mid(1), app);

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
