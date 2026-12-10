---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:00:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 163 |
| Sample Rate | 2.72/sec |
| Health Score | 170% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 74-78 cores)</summary>

```
1796914605 74
1796914610 74
1796914615 74
1796914620 74
1796914625 74
1796914630 74
1796914635 74
1796914640 74
1796914645 74
1796914650 74
1796914655 74
1796914660 74
1796914665 74
1796914670 76
1796914675 76
1796914680 76
1796914685 76
1796914690 78
1796914695 78
1796914700 78
```
</details>

---

