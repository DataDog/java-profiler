---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 09:47:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 54-87 cores)</summary>

```
1797864150 54
1797864155 54
1797864160 54
1797864165 54
1797864170 54
1797864175 54
1797864180 54
1797864185 82
1797864190 82
1797864195 87
1797864200 87
1797864205 87
1797864210 87
1797864215 87
1797864220 65
1797864225 65
1797864230 65
1797864235 65
1797864240 65
1797864245 65
```
</details>

---

