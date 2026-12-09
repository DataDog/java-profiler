---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 17:58:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 57-96 cores)</summary>

```
1796856797 87
1796856802 87
1796856807 96
1796856812 96
1796856817 87
1796856822 87
1796856827 87
1796856832 87
1796856837 87
1796856842 87
1796856847 87
1796856852 87
1796856857 87
1796856862 87
1796856867 87
1796856872 87
1796856877 87
1796856882 87
1796856887 87
1796856892 61
```
</details>

---

