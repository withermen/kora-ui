#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

int main(int argc, char** argv) {
    gtk_init(&argc, &argv);
    auto win = GTK_WINDOW(gtk_window_new(GTK_WINDOW_TOPLEVEL));
    gtk_window_set_decorated(win, FALSE);
    gtk_window_set_default_size(win, 800, 500);
    gtk_window_move(win, 0, 0);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    g_autoptr(FlDartProject) project = fl_dart_project_new();
    auto view = GTK_WIDGET(fl_view_new(project));
    gtk_container_add(GTK_CONTAINER(win), view);
    gtk_widget_show_all(GTK_WIDGET(win));
    gtk_widget_grab_focus(view);
    gtk_main();
}
