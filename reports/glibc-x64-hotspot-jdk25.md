---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 16:09:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 86 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 10 |
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 82-88 cores)</summary>

```
1797455107 86
1797455112 86
1797455117 86
1797455122 86
1797455127 86
1797455132 86
1797455137 86
1797455142 88
1797455147 88
1797455152 88
1797455157 88
1797455162 88
1797455167 88
1797455172 88
1797455178 86
1797455183 86
1797455188 84
1797455193 84
1797455198 84
1797455203 84
```
</details>

---

