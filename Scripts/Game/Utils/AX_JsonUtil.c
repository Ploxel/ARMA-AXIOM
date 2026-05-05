// ============================================================
// AXIOM Framework — AX_JsonUtil.c
// Lightweight JSON field extractor for Enforcer Script.
// Not a full parser — extracts named scalar fields only.
// Replace with JsonSerializer once full API is available.
// ============================================================

class AX_JsonUtil
{
	// --------------------------------------------------------
	// Extract a string value: "key": "value"
	// --------------------------------------------------------
	static string ExtractString(string json, string key)
	{
		string searchKey = string.Format("\"%1\":", key);
		int keyIdx = json.IndexOf(searchKey);

		if (keyIdx == -1)
			return string.Empty;

		int valueStart = keyIdx + searchKey.Length();

		// Skip whitespace
		while (valueStart < json.Length() && json[valueStart] == " ")
			valueStart++;

		if (valueStart >= json.Length() || json[valueStart] != "\"")
			return string.Empty;

		valueStart++;	// Skip opening quote

		int valueEnd = json.IndexOfFrom("\"", valueStart);
		if (valueEnd == -1)
			return string.Empty;

		return json.Substring(valueStart, valueEnd - valueStart);
	}

	// --------------------------------------------------------
	// Extract an integer value: "key": 123
	// --------------------------------------------------------
	static int ExtractInt(string json, string key)
	{
		string searchKey = string.Format("\"%1\":", key);
		int keyIdx = json.IndexOf(searchKey);

		if (keyIdx == -1)
			return 0;

		int valueStart = keyIdx + searchKey.Length();

		// Skip whitespace
		while (valueStart < json.Length() && json[valueStart] == " ")
			valueStart++;

		// Read digits (and optional minus)
		string numStr = string.Empty;
		int i = valueStart;

		if (i < json.Length() && json[i] == "-")
		{
			numStr += "-";
			i++;
		}

		while (i < json.Length() && json[i] >= "0" && json[i] <= "9")
		{
			numStr += json[i];
			i++;
		}

		if (numStr.IsEmpty() || numStr == "-")
			return 0;

		return numStr.ToInt();
	}

	// --------------------------------------------------------
	// Extract a float value: "key": 1.23
	// --------------------------------------------------------
	static float ExtractFloat(string json, string key)
	{
		string searchKey = string.Format("\"%1\":", key);
		int keyIdx = json.IndexOf(searchKey);

		if (keyIdx == -1)
			return 0.0;

		int valueStart = keyIdx + searchKey.Length();

		while (valueStart < json.Length() && json[valueStart] == " ")
			valueStart++;

		string numStr = string.Empty;
		int i = valueStart;

		if (i < json.Length() && json[i] == "-")
		{
			numStr += "-";
			i++;
		}

		while (i < json.Length() && (json[i] >= "0" && json[i] <= "9" || json[i] == "."))
		{
			numStr += json[i];
			i++;
		}

		if (numStr.IsEmpty())
			return 0.0;

		return numStr.ToFloat();
	}

	// --------------------------------------------------------
	// Extract a boolean value: "key": true / false
	// --------------------------------------------------------
	static bool ExtractBool(string json, string key)
	{
		string searchKey = string.Format("\"%1\":", key);
		int keyIdx = json.IndexOf(searchKey);

		if (keyIdx == -1)
			return false;

		int valueStart = keyIdx + searchKey.Length();

		while (valueStart < json.Length() && json[valueStart] == " ")
			valueStart++;

		return json.Substring(valueStart, 4) == "true";
	}

	// --------------------------------------------------------
	// Build a simple key-value JSON string
	// --------------------------------------------------------
	static string BuildSimple(string key, string value)
	{
		return string.Format("{\"%1\":\"%2\"}", key, value);
	}

	static string BuildInt(string key, int value)
	{
		return string.Format("{\"%1\":%2}", key, value);
	}
}
