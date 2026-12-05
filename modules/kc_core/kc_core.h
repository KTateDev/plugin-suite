/*******************************************************************************
 BEGIN_JUCE_MODULE_DECLARATION

  ID:                 kc_core
  vendor:             koolcrane
  version:            0.1.0
  name:               Koolcrane Core
  description:        Shared DSP, UI kit and plumbing for the plugin suite
  license:            Proprietary
  dependencies:       juce_audio_processors juce_audio_utils juce_dsp juce_gui_basics
  minimumCppStandard: 20

 END_JUCE_MODULE_DECLARATION
*******************************************************************************/

#pragma once
#define KC_CORE_H_INCLUDED

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <atomic>

#include "dsp/kc_LevelMeterSource.h"
#include "processor/kc_PluginProcessorBase.h"
#include "ui/kc_Theme.h"
#include "ui/kc_LookAndFeel.h"
#include "ui/kc_Knob.h"
#include "ui/kc_LevelMeter.h"
#include "ui/kc_Header.h"
