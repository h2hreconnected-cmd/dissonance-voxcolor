"""Import the shared mascot and offline validator from a pinned DISSONANCE revision."""
from pathlib import Path
from urllib.request import urlopen
base = 'https://raw.githubusercontent.com/h2hreconnected-cmd/dissonancevst/74e92549033b9c8ac9f7125a487c330af0f5b9d7/Source/Plugin/'
def get(name):
    with urlopen(base+name, timeout=60) as f:
        return f.read().decode('utf8')
Path('AboutCat.h').write_text(get('AboutCat.h'),encoding='utf8')
lines=get('Processor.cpp').splitlines()
def line(pattern):
    return next(l.strip() for l in lines if pattern in l)
init=line('Processor():AudioProcessor').split('layout()){')[1]
activate=line('bool activate(').split('if(!b){roomEnabled')[0]
assert init.startswith('auto t=licenseFile') and activate.endswith('activated.store(true);')
parts=[line(s) for s in ('static uint64_t licenseHash','static juce::File licenseFile','static juce::String licenseToken','static juce::String hnoeaToken','static juce::String betaToken')]
Path('Family.h').write_text('\n'.join(['struct Family {','std::atomic<bool> activated{false},beta{false},hnoea{false};',*parts,'Family(){'+init,activate+'return true;}','};']),encoding='utf8')
