#include <gtk/gtk.h>

typedef struct {
    GtkEntry *path;
    GtkTextBuffer *buffer;
    GtkLabel *status;
} Editor;

static void open_file(GtkButton *button, gpointer user_data)
{
    (void)button;
    Editor *editor = user_data;
    const char *path = gtk_editable_get_text(GTK_EDITABLE(editor->path));

    char *contents = NULL;
    gsize length = 0;
    GError *error = NULL;

    if (!g_file_get_contents(path, &contents, &length, &error)) {
        gtk_label_set_text(editor->status, error->message);
        g_error_free(error);
        return;
    }

    if (length > G_MAXINT || !g_utf8_validate(contents, (gssize)length, NULL)) {
        gtk_label_set_text(editor->status, "읽을 수 있는 UTF-8 텍스트 파일을 선택하세요.");
        g_free(contents);
        return;
    }

    gtk_text_buffer_set_text(editor->buffer, contents, (gint)length);
    gtk_label_set_text(editor->status, "파일을 열었습니다.");
    g_free(contents);
}

static void save_file(GtkButton *button, gpointer user_data)
{
    (void)button;
    Editor *editor = user_data;
    const char *path = gtk_editable_get_text(GTK_EDITABLE(editor->path));

    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(editor->buffer, &start, &end);
    char *contents = gtk_text_buffer_get_text(editor->buffer, &start, &end, TRUE);

    GError *error = NULL;
    if (g_file_set_contents(path, contents, -1, &error)) {
        gtk_label_set_text(editor->status, "파일을 저장했습니다.");
    } else {
        gtk_label_set_text(editor->status, error->message);
        g_error_free(error);
    }

    g_free(contents);
}

static void activate(GtkApplication *app, gpointer user_data)
{
    (void)user_data;
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "LAB3 텍스트 편집기");
    gtk_window_set_default_size(GTK_WINDOW(window), 560, 360);

    Editor *editor = g_new0(Editor, 1);
    g_object_set_data_full(G_OBJECT(window), "editor", editor, g_free);

    GtkWidget *layout = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_top(layout, 12);
    gtk_widget_set_margin_bottom(layout, 12);
    gtk_widget_set_margin_start(layout, 12);
    gtk_widget_set_margin_end(layout, 12);
    gtk_window_set_child(GTK_WINDOW(window), layout);

    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(layout), toolbar);

    GtkWidget *path = gtk_entry_new();
    editor->path = GTK_ENTRY(path);
    gtk_editable_set_text(GTK_EDITABLE(path), "sample.txt");
    gtk_widget_set_hexpand(path, TRUE);
    gtk_box_append(GTK_BOX(toolbar), path);

    GtkWidget *open = gtk_button_new_with_label("열기");
    GtkWidget *save = gtk_button_new_with_label("저장");
    gtk_box_append(GTK_BOX(toolbar), open);
    gtk_box_append(GTK_BOX(toolbar), save);

    GtkWidget *view = gtk_text_view_new();
    editor->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view), GTK_WRAP_WORD_CHAR);

    GtkWidget *scroller = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroller), view);
    gtk_widget_set_vexpand(scroller, TRUE);
    gtk_box_append(GTK_BOX(layout), scroller);

    GtkWidget *status = gtk_label_new("파일 경로를 입력하고 열기를 누르세요.");
    editor->status = GTK_LABEL(status);
    gtk_box_append(GTK_BOX(layout), status);

    g_signal_connect(open, "clicked", G_CALLBACK(open_file), editor);
    g_signal_connect(save, "clicked", G_CALLBACK(save_file), editor);
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv)
{
    GtkApplication *app = gtk_application_new("edu.lab3.texteditor", 0);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);

    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
