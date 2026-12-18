---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 06:47:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 39-59 cores)</summary>

```
1797594129 41
1797594134 41
1797594139 41
1797594144 41
1797594149 41
1797594154 41
1797594159 59
1797594164 59
1797594169 59
1797594174 59
1797594179 59
1797594184 59
1797594189 39
1797594194 39
1797594199 39
1797594204 39
1797594209 39
1797594214 39
1797594219 39
1797594224 39
```
</details>

---

