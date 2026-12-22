---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 07:08:55 EST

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
| CPU Cores (start) | 38 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 12 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 25-38 cores)</summary>

```
1797941071 38
1797941076 38
1797941081 38
1797941086 38
1797941091 38
1797941097 38
1797941102 38
1797941107 38
1797941112 38
1797941117 38
1797941122 38
1797941127 38
1797941132 38
1797941137 38
1797941142 38
1797941147 27
1797941152 27
1797941157 29
1797941162 29
1797941167 25
```
</details>

---

