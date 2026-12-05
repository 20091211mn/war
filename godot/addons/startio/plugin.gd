@tool
extends EditorPlugin
# يسجّل إضافة التصدير فقط عند تفعيل الإضافة (يُفعَّل في CI لبناء Gradle فقط)
var exp: EditorExportPlugin
func _enter_tree() -> void:
	exp = preload("res://addons/startio/export_plugin.gd").new()
	add_export_plugin(exp)
func _exit_tree() -> void:
	remove_export_plugin(exp)
