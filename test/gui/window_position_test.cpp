// hungarian-ui: the main window's place between runs (startup.window_position) and the scale
// remembered at close, through a real MainWindow on the offscreen platform.
//
// No VHDL oracle: host UI. The oracle is the decision (Viktor, 2026-12-02): at an interactive close
// the window's position is saved (not in full screen), and the scale too when it changed during the
// run; a scale only given on the command line (--scale) is not saved; the next start puts the window
// back where it was, unless that place is off every screen. The offscreen platform's one screen is
// 800x800 at 0,0 (QOffscreenScreen); the rows read it from the screen, not from this comment.
//
// Run: ./build/test/window_position_test

#include <QApplication>
#include <QFile>
#include <QScreen>
#include <QSettings>
#include <QTemporaryDir>

#include <cstdio>
#include <optional>
#include <string>

#include "gui/app_config.h"
#include "gui/main_window.h"
#include "gui/window_place.h"
#include "../row_id.h"

namespace {

int g_total = 0, g_pass = 0, g_fail = 0;

void check(const char* id, const char* desc, bool cond, const std::string& detail = {})
{
    report_row_id(id);
    ++g_total;
    if (cond) {
        ++g_pass;
    } else {
        ++g_fail;
        std::printf("  FAIL %s: %s", id, desc);
        if (!detail.empty()) std::printf(" [%s]", detail.c_str());
        std::printf("\n");
    }
}

std::string pt(const std::optional<QPoint>& p)
{
    return p ? std::to_string(p->x()) + "," + std::to_string(p->y()) : std::string("none");
}

// The file's raw value of `key` (a list joined with ','), "absent" when the key is not there.
std::string raw(const char* key)
{
    QSettings s(AppConfig::default_config_path(), QSettings::IniFormat);
    if (!s.contains(QLatin1String(key))) return "absent";
    const QVariant v = s.value(QLatin1String(key));
    if (v.userType() == QMetaType::QStringList) return v.toStringList().join(QLatin1Char(',')).toStdString();
    return v.toString().toStdString();
}

std::optional<QPoint> saved_position()
{
    AppConfig c;
    c.load();
    return c.data().window_position;
}

void fresh_file()
{
    QFile::remove(AppConfig::default_config_path());
}

void write_position(const QPoint& p)
{
    AppConfig c;
    c.load();
    c.data().window_position = p;
    c.save();
}

} // namespace

int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QTemporaryDir cfgdir;
    qputenv("JNEXT_CONFIG_DIR", cfgdir.path().toUtf8());
    QApplication app(argc, argv);

    {   // WPOS-01
        using window_place::position_visible;
        const QList<QRect> one{QRect(0, 0, 1920, 1080)};
        const QList<QRect> two{QRect(0, 0, 1920, 1080), QRect(1920, 0, 1280, 1024)};
        const QSize w(640, 560);
        std::string bad;
        auto want = [&](const char* name, bool got, bool expect) { if (got != expect) bad += std::string(name) + " "; };
        want("inside", position_visible(QPoint(100, 100), w, one), true);
        want("top-left corner", position_visible(QPoint(0, 0), w, one), true);
        want("left, 100 px showing", position_visible(QPoint(-540, 100), w, one), true);
        want("left, 99 px showing", position_visible(QPoint(-541, 100), w, one), false);
        want("right, 100 px showing", position_visible(QPoint(1820, 100), w, one), true);
        want("right, 99 px showing", position_visible(QPoint(1821, 100), w, one), false);
        want("title above the top", position_visible(QPoint(100, -1), w, one), false);
        want("title strip at the bottom edge", position_visible(QPoint(100, 1060), w, one), true);
        want("title strip cut by the bottom", position_visible(QPoint(100, 1061), w, one), false);
        want("second monitor, gone", position_visible(QPoint(2000, 100), w, one), false);
        want("second monitor, there", position_visible(QPoint(2000, 100), w, two), true);
        want("narrow window, all of it showing", position_visible(QPoint(1860, 0), QSize(60, 60), one), true);
        want("narrow window, 59 px showing", position_visible(QPoint(1861, 0), QSize(60, 60), one), false);
        want("no screens", position_visible(QPoint(0, 0), w, {}), false);
        want("empty window", position_visible(QPoint(0, 0), QSize(0, 0), one), false);
        check("WPOS-01", "a saved place is used only while the window's top 20 rows show at least 100 px (all of a narrower window) on one "
                         "screen: inside, at a corner and part-way off the left or right edge it is; 99 px, a title above the top or cut by "
                         "the bottom, an unplugged monitor, no screens or an empty window it is not",
              bad.empty(), bad);
    }

    {   // WPOS-02, WPOS-03
        fresh_file();
        std::optional<QPoint> at_close;
        {
            MainWindow w;
            w.show();
            QApplication::processEvents();
            w.move(123, 45);
            QApplication::processEvents();
            at_close = w.pos();
            w.close();
        }
        const std::string word = raw("startup/window_position");
        const std::optional<QPoint> got = saved_position();
        check("WPOS-02", "an interactive close saves the window's position: moved to 123,45, the file then holds [startup] window_position=123,45",
              at_close == std::optional<QPoint>(QPoint(123, 45)) && got == at_close && word == "123,45",
              "pos=" + pt(at_close) + " file=" + word);

        QPoint restored, off_before, off_after;
        {
            MainWindow w;   // the next start: it reads the file
            w.restore_window_position();
            restored = w.pos();
        }
        write_position(QPoint(5000, 4000));   // a monitor that is gone
        {
            MainWindow w;
            off_before = w.pos();
            w.restore_window_position();
            off_after = w.pos();
        }
        check("WPOS-03", "the next start puts the window back at the saved 123,45 before it is shown; a saved 5000,4000, off the offscreen "
                         "screen, leaves the window where the system puts it",
              restored == QPoint(123, 45) && off_after == off_before && off_after != QPoint(5000, 4000),
              "restored=" + pt(restored) + " off=" + pt(off_before) + "->" + pt(off_after));
    }

    {   // WPOS-04
        fresh_file();
        std::string cli_only, changed, pref_kept;
        {   // --scale 3 on the command line: the session's config says 3x, the file says 1x
            MainWindow w;
            AppConfigData session;
            session.window_scale_x2 = 6;
            w.apply_startup_config(session);
            w.show();
            QApplication::processEvents();
            w.close();
            cli_only = raw("startup/window_scale");
        }
        {   // started at 1x, View > 1.5x during the run
            MainWindow w;
            AppConfigData session;
            w.apply_startup_config(session);
            w.show();
            QApplication::processEvents();
            w.set_scale_x2(3);
            w.close();
            changed = raw("startup/window_scale");
        }
        {   // started at the saved 1.5x and left alone: stays 1.5x
            MainWindow w;
            AppConfig c;
            c.load();
            w.apply_startup_config(c.data());
            w.show();
            QApplication::processEvents();
            w.close();
            pref_kept = raw("startup/window_scale");
        }
        check("WPOS-04", "the scale is saved at close only when it changed during the run: a 3x given only on the command line leaves the "
                         "file's 1; started at 1x and switched to 1.5x it saves 1.5; started at 1.5x and left alone it stays 1.5",
              cli_only == "1" && changed == "1.5" && pref_kept == "1.5",
              "cli=" + cli_only + " changed=" + changed + " kept=" + pref_kept);
    }

    {   // WPOS-05
        fresh_file();
        write_position(QPoint(10, 20));
        std::string scale;
        {
            MainWindow w;
            AppConfigData session;
            w.apply_startup_config(session);
            w.set_unattended(true);   // --delayed-automatic-exit
            w.show();
            QApplication::processEvents();
            w.move(300, 200);
            w.set_scale_x2(4);
            QApplication::processEvents();
            w.close();
            scale = raw("startup/window_scale");
        }
        const std::optional<QPoint> got = saved_position();
        check("WPOS-05", "an unattended run (--delayed-automatic-exit, a signal) saves nothing at close: the saved 10,20 and the file's scale stay",
              got == std::optional<QPoint>(QPoint(10, 20)) && scale == "1",
              "pos=" + pt(got) + " scale=" + scale);
    }

    {   // WPOS-06
        fresh_file();
        write_position(QPoint(10, 20));
        bool full = false;
        {
            MainWindow w;
            w.show();
            QApplication::processEvents();
            w.move(200, 100);
            QApplication::processEvents();
            w.toggle_fullscreen();
            QApplication::processEvents();
            full = w.is_fullscreen();
            w.close();
        }
        const std::optional<QPoint> got = saved_position();
        check("WPOS-06", "closed in full screen, the saved position stays the one from before (10,20): full screen has no window place",
              full && got == std::optional<QPoint>(QPoint(10, 20)),
              std::string("full=") + (full ? "1" : "0") + " pos=" + pt(got));
    }

    {   // WPOS-07 - Custom size (Viktor, 2026-12-03): the scale word, the size and the maximised state
        fresh_file();
        QSize at_close;
        std::string scale, size, maxim;
        {
            MainWindow w;
            AppConfigData session;
            w.apply_startup_config(session);
            w.show();
            QApplication::processEvents();
            w.set_custom_scale(true);
            w.resize(700, 560);
            QApplication::processEvents();
            at_close = w.size();
            w.close();
            scale = raw("startup/window_scale");
            size = raw("startup/window_size");
            maxim = raw("startup/window_maximized");
        }
        bool custom = false, maximised = true;
        QSize restored;
        {
            MainWindow w;   // the next start
            w.restore_window_position();
            custom = w.custom_scale();
            maximised = w.start_maximized();
            restored = w.size();
        }
        check("WPOS-07", "closed in Custom size at 700x560 the file holds window_scale=custom, window_size=700,560 and "
                         "window_maximized=false; the next start opens in Custom size at 700x560, not maximised",
              at_close == QSize(700, 560) && scale == "custom" && size == "700,560" && maxim == "false" &&
                  custom && restored == at_close && !maximised,
              scale + " " + size + " " + maxim + " restored=" + std::to_string(restored.width()) + "x" +
                  std::to_string(restored.height()));
    }

    {   // WPOS-08 - a saved maximised Custom size, and a saved size without Custom size
        fresh_file();
        {
            AppConfig c;
            c.load();
            c.data().window_scale_custom = true;
            c.data().window_size = QSize(5000, 4000);   // bigger than the screen
            c.data().window_maximized = true;
            c.save();
        }
        bool maximised = false;
        QSize bounded;
        const QSize avail = QGuiApplication::primaryScreen()->availableGeometry().size();
        {
            MainWindow w;
            w.restore_window_position();
            maximised = w.start_maximized();
            bounded = w.size();
        }
        {
            AppConfig c;
            c.load();
            c.data().window_scale_custom = false;
            c.save();
        }
        bool step_max = true, step_custom = true;
        QSize step_size;
        {
            MainWindow w;
            const QSize before = w.size();
            w.restore_window_position();
            step_max = w.start_maximized();
            step_custom = w.custom_scale();
            step_size = w.size() == before ? QSize() : w.size();
        }
        check("WPOS-08", "a Custom size saved maximised starts maximised, its 5000x4000 size bounded to the screen's available area "
                         "screen; with a step saved the remembered size and maximised state are not used",
              maximised && bounded.width() <= avail.width() && bounded.height() <= avail.height() &&
                  bounded != QSize(5000, 4000) && !step_max && !step_custom &&
                  !step_size.isValid(),
              "bounded=" + std::to_string(bounded.width()) + "x" + std::to_string(bounded.height()) + " screen=" +
                  std::to_string(avail.width()) + "x" + std::to_string(avail.height()));
    }

    std::printf("\n==============================================\n");
    std::printf("Total: %4d  Passed: %4d  Failed: %4d  Skipped: %4d\n", g_total, g_pass, g_fail, 0);
    return g_fail == 0 ? 0 : 1;
}
