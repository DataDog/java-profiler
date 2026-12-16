---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 00:03:19 EST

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
| CPU Cores (start) | 35 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 66 |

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
<summary>CPU Timeline (5 unique values: 33-68 cores)</summary>

```
1797397157 35
1797397162 35
1797397167 33
1797397172 33
1797397177 33
1797397182 35
1797397187 35
1797397192 37
1797397197 37
1797397202 35
1797397207 35
1797397212 35
1797397217 68
1797397222 68
1797397228 68
1797397233 68
1797397238 68
1797397243 68
1797397248 66
1797397253 66
```
</details>

---

