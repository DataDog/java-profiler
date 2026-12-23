---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-23 00:06:49 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 9 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 49-66 cores)</summary>

```
1798002144 66
1798002149 66
1798002154 66
1798002159 66
1798002164 66
1798002169 66
1798002174 66
1798002179 66
1798002184 66
1798002189 66
1798002194 57
1798002199 57
1798002204 57
1798002209 57
1798002214 57
1798002219 57
1798002224 57
1798002229 57
1798002234 57
1798002239 57
```
</details>

---

