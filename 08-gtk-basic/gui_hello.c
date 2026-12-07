#include <gtk/gtk.h>

static void on_clicked(GtkButton *button, gpointer user_data)
{
    (void)button;
    GtkLabel *label = GTK_LABEL(user_data);
    gtk_label_set_text(label, "버튼을 눌렀습니다!");
}

static void activate(GtkApplication *app, gpointer user_data)
{
    (void)user_data;

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "LAB3 GTK 기본 실습");
    gtk_window_set_default_size(GTK_WINDOW(window), 360, 160);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(box, 20);
    gtk_widget_set_margin_start(box, 20);
    gtk_widget_set_margin_end(box, 20);
    gtk_window_set_child(GTK_WINDOW(window), box);

    GtkWidget *label = gtk_label_new("아래 버튼을 눌러 보세요.");
    GtkWidget *button = gtk_button_new_with_label("클릭");
    gtk_box_append(GTK_BOX(box), label);
    gtk_box_append(GTK_BOX(box), button);

    g_signal_connect(button, "clicked", G_CALLBACK(on_clicked), label);
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv)
{
    GtkApplication *app = gtk_application_new("edu.lab3.gtkbasic", 0);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);

    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
