---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:25:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 147 |
| Sample Rate | 2.45/sec |
| Health Score | 153% |
| Threads | 11 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (6 unique values: 82-94 cores)</summary>

```
1796833041 84
1796833046 84
1796833051 84
1796833056 84
1796833061 84
1796833066 84
1796833072 82
1796833077 82
1796833082 82
1796833087 82
1796833092 85
1796833097 85
1796833102 85
1796833107 94
1796833112 94
1796833117 92
1796833122 92
1796833127 92
1796833132 92
1796833137 92
```
</details>

---

