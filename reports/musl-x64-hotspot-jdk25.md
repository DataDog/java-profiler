---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 11:30:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1117 |
| Sample Rate | 18.62/sec |
| Health Score | 1164% |
| Threads | 12 |
| Allocations | 887 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1411 |
| Sample Rate | 23.52/sec |
| Health Score | 1470% |
| Threads | 16 |
| Allocations | 815 |

<details>
<summary>CPU Timeline (2 unique values: 75-78 cores)</summary>

```
1796747077 75
1796747082 75
1796747087 75
1796747092 75
1796747097 75
1796747102 78
1796747107 78
1796747112 78
1796747117 78
1796747122 78
1796747127 78
1796747132 78
1796747137 78
1796747142 78
1796747147 78
1796747152 78
1796747157 78
1796747162 78
1796747167 78
1796747172 78
```
</details>

---

