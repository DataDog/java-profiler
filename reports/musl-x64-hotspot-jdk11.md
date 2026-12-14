---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:19:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 12 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 7 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 69-81 cores)</summary>

```
1797264815 69
1797264820 69
1797264825 69
1797264830 69
1797264835 69
1797264840 69
1797264845 69
1797264850 69
1797264855 72
1797264860 72
1797264865 72
1797264870 72
1797264875 72
1797264880 72
1797264885 72
1797264890 81
1797264895 81
1797264900 81
1797264905 81
1797264910 81
```
</details>

---

