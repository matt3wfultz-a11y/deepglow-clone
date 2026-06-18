// DeepGlowClone.jsx
// ScriptUI panel for After Effects that reproduces the "Deep Glow" look
// (multi-octave bloom: threshold highlights -> several blur passes -> additive composite)
// using only stock After Effects effects, so no native plugin/compiler is required.
//
// Install: copy this file into
//   Adobe After Effects <version>/Scripts/ScriptUI Panels/
// then open it from Window > DeepGlowClone.jsx inside After Effects.

(function (thisObj) {
  var EFFECTS = {
    levels: "ADBE Easy Levels2",
    blur: "ADBE Gaussian Blur 2", // Fast Box Blur
    tint: "ADBE Tint"
  };

  function buildUI(thisObj) {
    var win = (thisObj instanceof Panel)
      ? thisObj
      : new Window("palette", "Deep Glow Clone", undefined, { resizeable: true });

    win.orientation = "column";
    win.alignChildren = ["fill", "top"];
    win.spacing = 8;
    win.margins = 12;

    var grp = win.add("group");
    grp.orientation = "column";
    grp.alignChildren = ["fill", "top"];

    function addSlider(label, min, max, value) {
      var row = grp.add("group");
      row.orientation = "row";
      row.alignChildren = ["left", "center"];
      var lbl = row.add("statictext", undefined, label);
      lbl.preferredSize.width = 90;
      var slider = row.add("slider", undefined, value, min, max);
      slider.preferredSize.width = 140;
      var edit = row.add("edittext", undefined, String(value));
      edit.characters = 5;

      slider.onChanging = function () { edit.text = Math.round(slider.value); };
      edit.onChange = function () {
        var v = parseFloat(edit.text);
        if (isNaN(v)) v = slider.value;
        v = Math.max(min, Math.min(max, v));
        slider.value = v;
        edit.text = String(v);
      };
      return slider;
    }

    var thresholdSlider = addSlider("Threshold", 0, 255, 180);
    var intensitySlider = addSlider("Intensity %", 0, 500, 150);
    var radiusSlider = addSlider("Radius", 1, 200, 40);
    var passesSlider = addSlider("Passes", 1, 6, 4);

    var tintRow = grp.add("group");
    tintRow.orientation = "row";
    var tintCheck = tintRow.add("checkbox", undefined, "Tint Glow Color");
    var colorSwatch = tintRow.add("button", undefined, "", { name: "colorSwatch" });
    colorSwatch.preferredSize = [30, 18];
    var glowColor = [1, 1, 1]; // white = no tint shift
    colorSwatch.onClick = function () {
      var c = $.colorPicker();
      if (c >= 0) {
        glowColor = [
          ((c >> 16) & 255) / 255,
          ((c >> 8) & 255) / 255,
          (c & 255) / 255
        ];
      }
    };

    var compositeDropdown = win.add("dropdownlist", undefined, ["Original + Glow", "Glow Only"]);
    compositeDropdown.selection = 0;

    var applyBtn = win.add("button", undefined, "Apply Deep Glow");

    applyBtn.onClick = function () {
      app.beginUndoGroup("Apply Deep Glow Clone");
      try {
        applyDeepGlow({
          threshold: thresholdSlider.value,
          intensity: intensitySlider.value / 100,
          radius: radiusSlider.value,
          passes: Math.round(passesSlider.value),
          useTint: tintCheck.value,
          tintColor: glowColor,
          glowOnly: compositeDropdown.selection.index === 1
        });
      } catch (e) {
        alert("Deep Glow Clone error: " + e.toString());
      }
      app.endUndoGroup();
    };

    win.layout.layout(true);
    return win;
  }

  function getActiveCompAndLayers() {
    var comp = app.project.activeItem;
    if (!(comp instanceof CompItem)) {
      alert("Select/open a composition first.");
      return null;
    }
    var layers = comp.selectedLayers;
    if (!layers || layers.length === 0) {
      alert("Select at least one layer to apply the glow to.");
      return null;
    }
    return { comp: comp, layers: layers };
  }

  function applyDeepGlow(opts) {
    var ctx = getActiveCompAndLayers();
    if (!ctx) return;
    var comp = ctx.comp;

    for (var i = 0; i < ctx.layers.length; i++) {
      var sourceLayer = ctx.layers[i];
      buildGlowForLayer(comp, sourceLayer, opts);
    }
  }

  function buildGlowForLayer(comp, sourceLayer, opts) {
    var glowLayers = [];

    for (var p = 0; p < opts.passes; p++) {
      var dup = sourceLayer.duplicate();
      dup.name = sourceLayer.name + " Glow Pass " + (p + 1);
      dup.moveBefore(sourceLayer);

      // Isolate highlights above the threshold.
      var levels = dup.Effects.addProperty(EFFECTS.levels);
      levels.property("Input Black").setValue(opts.threshold);

      // Each pass blurs at an increasing radius (octave), then they all
      // sum together additively for a "deep", soft multi-scale bloom.
      var passRadius = opts.radius * Math.pow(2, p) / Math.pow(2, opts.passes - 1);
      var blur = dup.Effects.addProperty(EFFECTS.blur);
      blur.property("Blurriness").setValue(Math.max(1, passRadius));
      blur.property("Blur Dimensions").setValue(3); // both directions

      if (opts.useTint) {
        var tint = dup.Effects.addProperty(EFFECTS.tint);
        tint.property("Map White To").setValue(opts.tintColor.concat([1]));
      }

      dup.blendingMode = BlendingMode.ADD;
      dup.opacity.setValue(100 * opts.intensity / opts.passes);

      glowLayers.push(dup);
    }

    if (opts.glowOnly) {
      sourceLayer.enabled = false;
    }
  }

  var myPanel = buildUI(thisObj);
  if (myPanel instanceof Window) {
    myPanel.center();
    myPanel.show();
  }
})(this);
