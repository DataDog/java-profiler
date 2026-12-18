---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 09:32:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 47-56 cores)</summary>

```
1797604114 49
1797604119 49
1797604124 49
1797604129 49
1797604134 49
1797604139 49
1797604144 49
1797604149 49
1797604154 49
1797604159 49
1797604164 49
1797604169 49
1797604174 51
1797604179 51
1797604184 51
1797604189 47
1797604194 47
1797604199 47
1797604204 47
1797604209 47
```
</details>

---

