---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 16:13:41 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 24-54 cores)</summary>

```
1796764119 50
1796764124 50
1796764129 50
1796764134 50
1796764139 52
1796764144 52
1796764149 52
1796764154 52
1796764159 52
1796764164 52
1796764169 52
1796764174 50
1796764179 50
1796764184 52
1796764189 52
1796764194 52
1796764199 52
1796764204 54
1796764209 54
1796764214 24
```
</details>

---

