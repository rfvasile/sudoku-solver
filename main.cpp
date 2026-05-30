#include <gtkmm.h>
#include <memory>
#include <string>
#include <iostream>

#include "MainWindow.h"

int main(int argc, char **argv) {
  auto app =
    Gtk::Application::create(argc, argv,
			     "org.gtkmm.examples.base");

  MainWindow mWindow(app);

  return app->run(mWindow);
}
