// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <QApplication>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "noisefunctionparser.h"
#include "qtstateobservermaindialog.h"
#include "qtstateobservermenudialog.h"
#include "stateobservermenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_noise_function_parser()
{
  const ribi::NoiseFunctionParser f("t * 2", "t");
  check(f.Evaluate(3.0) == 6.0, "Evaluate");
  const ribi::NoiseFunctionParser g("rand(1)", "t");
  check(g.Evaluate(0.0) >= 0.0 && g.Evaluate(0.0) <= 1.0, "The rand function");
  try
  {
    ribi::NoiseFunctionParser("t +", "t");
    check(false, "An invalid function must throw");
  }
  catch (const std::runtime_error&) {}
}

void test_menu_dialog()
{
  ribi::StateObserverMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"StateObserver", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"StateObserver"} ) == 1, "Without arguments, show the help");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(200);
}

void test_qt_main_dialog()
{
  ribi::QtStateObserverMainDialog d;
  d.show();
  // An invalid noise function is not used
  d.findChild<QLineEdit*>("edit_noise")->setText("t +");
  d.findChild<QLineEdit*>("edit_noise")->setText("100 + rand(10)");
  // Use the symmetrical alpha filters as well
  d.findChild<QCheckBox*>("check_miso_1")->click();
  d.findChild<QCheckBox*>("check_miso_2")->click();
  // Show all and no filters
  for (QGroupBox * const box: d.findChildren<QGroupBox*>())
  {
    if (!box->isCheckable()) continue;
    box->setChecked(true);
  }
  d.findChild<QPushButton*>("button_rerun")->click();
  for (QGroupBox * const box: d.findChildren<QGroupBox*>())
  {
    if (!box->isCheckable()) continue;
    box->setChecked(false);
  }
  d.findChild<QPushButton*>("button_rerun")->click();
  check(d.isVisible(), "The dialog is shown");
}

void test_qt_menu_dialog()
{
  ribi::QtStateObserverMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  check(d.isVisible(), "The menu is visible");
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_noise_function_parser();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
