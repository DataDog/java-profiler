---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 04:56:52 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 80-91 cores)</summary>

```
1797501166 82
1797501171 82
1797501176 82
1797501181 82
1797501186 82
1797501191 91
1797501196 91
1797501201 91
1797501206 88
1797501211 88
1797501216 80
1797501221 80
1797501226 80
1797501231 80
1797501236 80
1797501241 80
1797501246 80
1797501251 80
1797501256 80
1797501261 80
```
</details>

---

