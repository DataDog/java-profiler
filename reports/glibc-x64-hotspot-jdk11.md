---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-31 05:53:15 EST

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
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (3 unique values: 64-92 cores)</summary>

```
1798714137 66
1798714142 66
1798714147 66
1798714152 66
1798714157 64
1798714162 64
1798714167 64
1798714172 64
1798714177 64
1798714182 64
1798714187 64
1798714192 64
1798714197 64
1798714202 64
1798714207 64
1798714212 64
1798714217 64
1798714222 64
1798714227 64
1798714232 64
```
</details>

---

