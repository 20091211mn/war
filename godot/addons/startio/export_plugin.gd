@tool
extends EditorExportPlugin
const APP_ID := "211166213"
func _get_name() -> String: return "StartioExport"
func _supports_platform(platform: EditorExportPlatform) -> bool: return platform is EditorExportPlatformAndroid
func _get_android_libraries(platform: EditorExportPlatform, debug: bool) -> PackedStringArray:
	return PackedStringArray(["res://addons/startio/bin/startio-release.aar"])
func _get_android_dependencies(platform: EditorExportPlatform, debug: bool) -> PackedStringArray:
	return PackedStringArray(["com.startapp:inapp-sdk:5.3.1"])
func _get_android_manifest_application_element_contents(platform: EditorExportPlatform, debug: bool) -> String:
	return '<meta-data android:name="org.godotengine.plugin.v2.StartioPlugin" android:value="org.warzone.startio.StartioPlugin"/>\n<meta-data android:name="com.startapp.sdk.APPLICATION_ID" android:value="%s"/>' % APP_ID
